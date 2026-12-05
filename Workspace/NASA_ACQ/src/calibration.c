/*
 * MIT License
 *
 * Copyright (c) 2024 Osprey DCS
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/*
 * Calibration factors
 */

#include <stdio.h>
#include <stdint.h>
#include <xparameters.h>
#include <xiic.h>
#include "ad7768.h"
#include "calibration.h"
#include "config.h"
#include "ffs.h"
#include "gpio.h"
#include "iicFPGA.h"
#include "util.h"

#define CHANNEL_COUNT ((CFG_AD7768_CHIP_COUNT) * (CFG_AD7768_ADC_PER_CHIP))
#define MAGIC 0x3789ECF6

/*
 * QuartzV1 boards have no EEPROM so the best we can
 * do is keep the calibration values in Marble flash.
 * Detect Marble/Quartz mismatches resulting from hardware swaps by storing
 * the Quartz serial number with the other calibration values.
 */

/*
 * EEPROM IIC 7-bit address
 */
#define EEPROM_ADDRESS7 0x57

struct calEEPROM {
    uint32_t magic;
    uint32_t calibrationDate;
    uint8_t  offsets[3*CHANNEL_COUNT];
    uint8_t  gains[3*CHANNEL_COUNT];
    uint32_t quartzSerialNumber;
    uint32_t checksum;
};

enum statusCodes {
    S_VALID,
    S_UNREAD,
    S_READ_FAULT,
    S_BAD_MAGIC,
    S_BAD_CHECKSUM,
    S_WRITE_FAULT,
    S_MARBLE_QUARTZ_MISMATCH
};

static int32_t status = S_UNREAD;
static struct calEEPROM buf;
static uint32_t calibrationDate;
static int32_t offsets[CHANNEL_COUNT];
static int32_t gains[CHANNEL_COUNT];
static int hasChanged;
static const char name[] = "Calibration.bin";
static int quartzEEPROMinitDone;

int
readEEPROM_Marble(void)
{
    FIL fil;
    FRESULT fr;
    unsigned int nRead;

    if ((fr = f_open(&fil, name, FA_READ)) != FR_OK) {
        status = S_READ_FAULT;
        return 0;
    }
    fr = f_read(&fil, (char *)&buf, sizeof buf, &nRead);
    f_close(&fil);
    if ((fr != FR_OK)
     || (nRead != sizeof buf)) {
        status = S_READ_FAULT;
        return 0;
    }
    if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Read cal from Marble.\n");
    }
    return 1;
}

int
readEEPROM_Quartz(void)
{
    int address = 0;
    int nLeft = sizeof buf;
    unsigned char *cp = (unsigned char *)&buf;
    unsigned char cbuf[2];
    if (!quartzEEPROMinitDone) return 0;
    while (nLeft) {
        int nReq = nLeft;
        /* Dynamic operation can transfer at most 255 bytes */
        if (nReq > 255) nReq = 255;
        cbuf[0] = address >> 8;
        cbuf[1] = address;
        if (XIic_DynSend(XPAR_IIC_QUARTZ_BASEADDR, EEPROM_ADDRESS7, cbuf, 2,
                                                    XIIC_REPEATED_START) != 2) {
            printf("Calibration XIic_DynSend failed!\n");
            break;
        }
        if (XIic_DynRecv(XPAR_IIC_QUARTZ_BASEADDR, EEPROM_ADDRESS7, cp, nReq)
                                                                      != nReq) {
            printf("Calibration XIic_DynRecv failed!");
            break;
        }
        cp += nReq;
        address += nReq;
        nLeft -= nReq;
    }
    if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Read cal from Quartz.\n");
    }
    return 1;
}

int
readEEPROM(void)
{
    if (readEEPROM_Quartz()) return 1;
    return readEEPROM_Marble();
}

int
writeEEPROM_Marble(void)
{
    FIL fil;
    FRESULT fr;
    unsigned int nWritten;

    if ((fr = f_open(&fil, name, FA_CREATE_ALWAYS | FA_WRITE)) != FR_OK) {
        status = S_WRITE_FAULT;
        return -1;
    }
    fr = f_write(&fil, (char *)&buf, sizeof buf, &nWritten);
    f_close(&fil);
    if ((fr != FR_OK)
     || (nWritten != sizeof buf)) {
        status = S_WRITE_FAULT;
        return 0;
    }
    if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Wrote cal to Marble.\n");
    }
    return 1;
}

int
writeEEPROM_Quartz(void)
{
    /*
     * All devices should be able to handle a page size of 16, but things
     * lock up when I try that.  Perhaps there's an issue in the XIIC code
     * with writes larger than the transmitter FIFO?
     * The easy way out is just to limit the write size.
     */
    const int pageSize = 8;
    const unsigned char *cp = (unsigned char *)&buf;
    unsigned char cbuf[2+pageSize];
    int address = 0;
    int nLeft = sizeof buf;
    if (!quartzEEPROMinitDone) return 0;
    while (nLeft) {
        uint32_t then;
        int writeSize, nSend = nLeft;
        cbuf[0] = address >> 8;
        cbuf[1] = address;
        if (nSend > pageSize) nSend = pageSize;
        memcpy(&cbuf[2], cp, nSend);
        writeSize = 2 + nSend;
        if (XIic_DynSend(XPAR_IIC_QUARTZ_BASEADDR, EEPROM_ADDRESS7, cbuf,
                                           writeSize, XIIC_STOP) != writeSize) {
            return 0;
        }
        /*
         * Poll for completion
         */
        then = microsecondsSinceBoot();
        while (XIic_DynSend(XPAR_IIC_QUARTZ_BASEADDR, EEPROM_ADDRESS7, cbuf,
                                                           1, XIIC_STOP) != 1) {
            if ((microsecondsSinceBoot() - then) > 20000) {
                printf("EEPROM write failed to complete.\n");
                return 0;
            }
        }
        nLeft -= nSend;
        cp += nSend;
        address += nSend;
    }
    if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Wrote cal to Quartz.\n");
    }
    return 1;
}

int
writeEEPROM(void)
{
    int r1 = writeEEPROM_Marble();
    int r2 = writeEEPROM_Quartz();
    return (r1 || r2);
}

static int32_t *
getAddr(int index)
{
    if (index < 0) return NULL;
    if (index < CHANNEL_COUNT) return &offsets[index];
    index -= CHANNEL_COUNT;
    if (index < CHANNEL_COUNT) return &gains[index];
    index -= CHANNEL_COUNT;
    switch (index) {
    case 0: return (int32_t *)&calibrationDate;
    case 1: return &status;
    default: return NULL;
    }
}

void
calibrationSetValue(int index, int value)
{
    int32_t i32Value, *vp;
    static uint32_t unwrittenOffsets = ~0;
    static uint32_t unwrittenGains = ~0;
    if ((vp = getAddr(index)) == NULL) return;
    if (index < CHANNEL_COUNT) {
        if (value < -1000000) {
            value = -1000000;
        }
        if (value > 1000000) {
            value = 1000000;
        }
        ad7768SetOfst(index, value);
        unwrittenOffsets &= ~((uint32_t)1 << index);
    }
    else if (index < (2 * CHANNEL_COUNT)) {
        if (value < -50000) {
            value = -50000;
        }
        if (value > 50000) {
            value = 50000;
        }
        ad7768SetGain(index - CHANNEL_COUNT, value);
        unwrittenGains &= ~((uint32_t)1 << (index - CHANNEL_COUNT));
    }
    else {
        if (debugFlags & DEBUGFLAG_CALIBRATION) {
            printf("CAL[%d] = %d\n", index, value);
        }
    }
    i32Value = (int32_t)value;
    if (i32Value != *vp) {
        *vp = i32Value;
        hasChanged = 1;
    }
    if ((unwrittenOffsets == 0) && (unwrittenGains == 0)) {
        status = S_VALID;
    }
}

int
calibrationGetValue(int index)
{
    int32_t *vp;
    if ((vp = getAddr(index)) == NULL) return 0;
    return *vp;
}

int
calibrationStatus(void)
{
    return status;
}

static void
pack(uint8_t *cp, uint32_t value)
{
    cp[0] = value >> 16;
    cp[1] = value >> 8;
    cp[2] = value;
}

void
calibrationWrite(void)
{
    if (hasChanged) {
        int i;
        uint32_t checksum = 0, *lp;
        if (debugFlags & DEBUGFLAG_CALIBRATION) {
            printf("Write calibration EEPROM.\n");
        }
        buf.magic = MAGIC;
        buf.calibrationDate = calibrationDate;
        for (i = 0 ; i < CHANNEL_COUNT ; i++) {
            pack(&buf.offsets[3*i], offsets[i]);
            pack(&buf.gains[3*i], gains[i]);
        }
        buf.quartzSerialNumber = iicFPGAgetSerialNumber(0);
        lp = (uint32_t *)&buf;
        while (lp < &buf.checksum) {
            checksum += *lp++;
        }
        buf.checksum = checksum;
        if (writeEEPROM()) {
            status = S_VALID;
        }
        else {
            printf("Calibration EEPROM write failed!\n");
            status = S_WRITE_FAULT;
        }
        hasChanged = 0;
    }
    else if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Ignore request to write unchanged calibration.\n");
    }
}

static void
calibrationInitQuartz(void)
{
    uint32_t whenStarted;
    uint32_t sr;
    if (XIic_DynInit(XPAR_IIC_QUARTZ_BASEADDR) != XST_SUCCESS) {
        printf("Calibration XIic_DynInit failed!\n");
        return;
    }
    /* Remove reset */
    XIic_WriteReg(XPAR_IIC_FPGA_BASEADDR, XIIC_GPO_REG_OFFSET, 0x1);
    whenStarted = microsecondsSinceBoot();
    while (((sr=XIic_ReadReg(XPAR_IIC_FPGA_BASEADDR, XIIC_SR_REG_OFFSET)) &
                                             (XIIC_SR_RX_FIFO_EMPTY_MASK |
                                              XIIC_SR_TX_FIFO_EMPTY_MASK |
                                              XIIC_SR_BUS_BUSY_MASK)) !=
                                             (XIIC_SR_RX_FIFO_EMPTY_MASK |
                                              XIIC_SR_TX_FIFO_EMPTY_MASK)) {
        if ((microsecondsSinceBoot() - whenStarted) > 1000000) {
            printf("Calibration IIC not ready  SR:%08X!\n", sr);
            return;
        }
    }
    quartzEEPROMinitDone = 1;
}

static int
unpack(const uint8_t *cp)
{
    uint32_t value = (cp[0] << 16) | (cp[1] << 8) | cp[2];
    if (value & 0x800000) value |= 0xFF000000;
    return value;
}

static int
checksumMatch(uint32_t *lp, int n)
{
    int i;
    uint32_t checksum = 0;
    for (i = 0 ; i < (n - 1) ; i++) {
        checksum += *lp++;
    }
    return (*lp == checksum);
}

int
calibrationInit(void)
{
    int i;
    int writeNewFormat = 0;
    int n;
    calibrationInitQuartz();
    if (!readEEPROM()) {
        printf("Calibration fault -- EEPROM read error.\n");
        status = S_READ_FAULT;
        return 0;
    }
    if (buf.magic != MAGIC) {
        printf("Calibration fault -- Bad magic number.\n");
        status = S_BAD_MAGIC;
        return 0;
    }
    n = sizeof(buf) / sizeof(uint32_t);
    if (!checksumMatch((uint32_t *)&buf, n)) {
        /*
         * Perhaps this is an old-style format (without Quartz serial number).
         * If so, accept it and store it in new-style format.
         */
        if (checksumMatch((uint32_t *)&buf, n - 1)) {
            printf("Old-format calibration -- will rewrite in new format.\n");
            buf.quartzSerialNumber = iicFPGAgetSerialNumber(0);
            writeNewFormat = 1;
        }
        else {
            printf("Calibration fault -- Bad checksum.\n");
            status = S_BAD_CHECKSUM;
            return 0;
        }
    }
    if (buf.quartzSerialNumber != iicFPGAgetSerialNumber(0)) {
        printf("Calibration fault -- Marble/Quartz mismatch.\n");
            status = S_MARBLE_QUARTZ_MISMATCH;
            return 0;
    }
    calibrationDate = buf.calibrationDate;
    if (debugFlags & DEBUGFLAG_CALIBRATION) {
        printf("Calibration date: %u\n", calibrationDate);
    }
    for (i = 0 ; i < CHANNEL_COUNT ; i++) {
        offsets[i] = unpack(&buf.offsets[3*i]);
        gains[i] = unpack(&buf.gains[3*i]);
    }
    status = S_VALID;
    if (writeNewFormat) {
        hasChanged = 1;
        calibrationWrite();
    }
    return 1;
}

void
calibrationApply(void)
{
    int i;
    for (i = 0 ; i < CHANNEL_COUNT ; i++) {
        ad7768SetOfst(i, offsets[i]);
        ad7768SetGain(i, gains[i]);
    }
}
