MMI_V1 = ../../../NASA_ACQ_Q1.runs/impl_1/NASA_ACQ.mmi
BIT_V1 = ../../../NASA_ACQ_Q1.runs/impl_1/NASA_ACQ.bit
IMAGE_V1 = quartzV1.bit
MMI_V2 = ../../../NASA_ACQ_Q2.runs/impl_1/NASA_ACQ.mmi
BIT_V2 = ../../../NASA_ACQ_Q2.runs/impl_1/NASA_ACQ.bit
IMAGE_V2 = quartzV2.bit

ELF = ../Release/NASA_ACQ.elf

.PHONY: srCheck elfCheck
all: srcCheck elfCheck $(IMAGE_V1) $(IMAGE_V2)

srcCheck:
	cd ../src ; make

elfCheck:
	cd ../Release ; make all

$(IMAGE_V1): $(MMI_V1) $(BIT_V1) $(ELF)
	updatemem -force \
              -out "$(IMAGE_V1)" \
              -meminfo "$(MMI_V1)" \
              -bit "$(BIT_V1)" \
              -proc bd_i/microblaze_0 \
              -data "$(ELF)"

$(IMAGE_V2): $(MMI_V2) $(BIT_V2) $(ELF)
	updatemem -force \
              -out "$(IMAGE_V2)" \
              -meminfo "$(MMI_V2)" \
              -bit "$(BIT_V2)" \
              -proc bd_i/microblaze_0 \
              -data "$(ELF)"

clean:
	rm -f vitis_pid*.str *.jou *.log chk*.bin

realclean: clean
	rm -f "$(IMAGE_V1)" "$(IMAGE_V2)"
