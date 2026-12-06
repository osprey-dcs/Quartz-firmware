setws Workspace

platform create -name Quartz_platform -hw Quartz.xsa -os standalone -proc microblaze_0

bsp config -append extra_compiler_flags {-Os}

# needs generated Quartz_platform/hw/drivers/
exec make -C Workspace/NASA_ACQ/src

app create -name Quartz_app -platform Quartz_platform -os standalone -proc microblaze_0 -template "Empty Application(C)"

importsources -name Quartz_app -path Workspace/NASA_ACQ/src -linker-script

app config -name Quartz_app -set build-config "Release"

# app config -name test -info compiler-optimization
app config -name Quartz_app -set compiler-optimization {Optimize for size (-Os)}

# find generated files in src directory
app config -name Quartz_app -add include-path ../../NASA_ACQ/src/

app build -name Quartz_app
