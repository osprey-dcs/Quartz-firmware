/*
 * MIT License
 *
 * Copyright (c) 2023 Osprey DCS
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
 * Merge MPS tripped status from downstream nodes
 */

#include <stdio.h>
#include <xparameters.h>
#include "evg.h"
#include "gpio.h"
#include "mpsMerge.h"
#include "systemParameters.h"
#include "util.h"

#define CSR_R_REQUIRED_MASK     0xFF
#define CSR_R_FORCE_TRIP_MASK   0xFF00
#define CSR_R_FORCE_TRIP_SHIFT  8
#define CSR_R_TRIPPED_MASK      0xFF0000
#define CSR_R_TRIPPED_SHIFT     16
#define CSR_W_SET_FORCE_TRIP    0x2000
#define CSR_W_SET_REQUIRED      0x1000

void
mpsMergeSetRequiredLinks(uint32_t requiredLinks)
{
    /*
     * The first link is the EVR and so can never be required.
     * The second link on EVG nodes is the uplink and so cannot be required.
     */
    requiredLinks &= ((1 << CFG_MGT_COUNT) - 1) & (~(isEVG() ? 0x1 : 0x3));
    GPIO_WRITE(GPIO_IDX_MPS_MERGE_CSR, CSR_W_SET_REQUIRED | requiredLinks);
}

uint32_t
mpsMergeGetRequiredLinks(void)
{
    return GPIO_READ(GPIO_IDX_MPS_MERGE_CSR) & CSR_R_REQUIRED_MASK;
}

void
mpsMergeSetForceTrip(uint32_t mpsOutputs)
{
    mpsOutputs &= (1 << CFG_MPS_OUTPUT_COUNT) - 1;
    GPIO_WRITE(GPIO_IDX_MPS_MERGE_CSR, CSR_W_SET_FORCE_TRIP | mpsOutputs);
}

uint32_t
mpsMergeGetForceTrip(void)
{
    return (GPIO_READ(GPIO_IDX_MPS_MERGE_CSR) & CSR_R_FORCE_TRIP_MASK)
                                                      >> CSR_R_FORCE_TRIP_SHIFT;
}

uint32_t
mpsMergeGetTripped(void)
{
    return (GPIO_READ(GPIO_IDX_MPS_MERGE_CSR) & CSR_R_TRIPPED_MASK)
                                                         >> CSR_R_TRIPPED_SHIFT;
}
