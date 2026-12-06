QUARTZ_VERSION ?= 1

# friendly name for final bit stream using git commit date and hash
# "20261006-0b230ec"
CNAME:=$(shell git log -n1 --format=format:%cd-%h --date=format:%Y%m%d HEAD)

# source for generation by IP packager
IP_SRC:=$(shell git ls-files NASA_ACQ.srcs/sources_1/bd/bd/ NASA_ACQ.srcs/sources_1/ip/ ip_repo)

# source for vivado
HDL_SRC:=$(shell git ls-files NASA_ACQ.srcs/sources_1/hdl/ NASA_ACQ.srcs/sources_1/quartzV$(QUARTZ_VERSION) )

# source for vitis
APP_SRC:=$(shell git ls-files Workspace/)

all: QUARTZ_V$(QUARTZ_VERSION)-$(CNAME).bit

clean:
	# vivado debris
	rm -rf *.gen *.cache *.hw *.runs
	# vitis debris
	rm -rf Workspace/.metadata Workspace/*_platform Workspace/*_app

.PHONY: all clean

# step 1.1: instantiate IP from iprepo/
#  note: "NASA_ACQ.gen/" is baked into *.bd and *.xci, so can't be different for V1 vs. V2 :(
NASA_ACQ.gen/sources_1/bd/bd/hdl/bd_wrapper.v: $(IP_SRC)
	# remove previously generated
	rm -rf NASA_ACQ.gen
	vivado -mode batch -source BuildScripts/PrepareFirmware.tcl QUARTZ_V$(QUARTZ_VERSION).xpr
	touch --no-create $@

# step 1.2: Generate special verilog header
#   same for Q1 and Q2
NASA_ACQ.srcs/sources_1/hdl/gpio.v: \
  Workspace/NASA_ACQ/src/config.h \
  Workspace/NASA_ACQ/src/gpio.h \
  Workspace/NASA_ACQ/src/createVerilogHeader.py
	python3 $(filter %.py,$^) -o $@ $(filter %.h,$^)

# step 2: primary synth and bit stream creation (the slow part)
Quartz.xsa: $(HDL_SRC) \
	NASA_ACQ.srcs/sources_1/hdl/gpio.v \
	NASA_ACQ.gen/sources_1/bd/bd/hdl/bd_wrapper.v
	vivado -mode batch -source BuildScripts/BuildFirmware.tcl QUARTZ_V$(QUARTZ_VERSION).xpr
	touch --no-create $@

# step 3: Generate BSP and build ublaze application
Workspace/Quartz_app/Release/Quartz_app.elf: Quartz.xsa $(APP_SRC)
	rm -rf Workspace/.metadata Workspace/Quartz_platform Workspace/Quartz_app
	xsct BuildScripts/BuildApp.tcl
	touch --no-create $@

# step 4: add ublaze application into primary bit stream
Workspace/NASA_ACQ/build/Quartz.bit: Workspace/Quartz_app/Release/Quartz_app.elf
	updatemem -force \
	-out "$@" \
	-bit "QUARTZ_V$(QUARTZ_VERSION).runs/impl_1/QUARTZ_V$(QUARTZ_VERSION).bit" \
	-meminfo "Workspace/Quartz_platform/hw/Quartz.mmi" \
	-proc bd_i/microblaze_0 \
	-data "$<"

# step 5: give final bit stream  a friendly name
QUARTZ_V$(QUARTZ_VERSION)-$(CNAME).bit: Workspace/NASA_ACQ/build/Quartz.bit
	cp $< QUARTZ_V$(QUARTZ_VERSION)-latest.bit
	cp $< $@

PRINT.%:
	@echo "$* = $($*)"

.PHONY: PRINT.%
