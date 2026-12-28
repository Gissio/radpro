Import("env")

# Leaves out the compiler's startup files (static constructors, exit()), which
# the firmware does not use. In build_flags, -nostartfiles does not reach the
# linker.
# The linker fails if link-time optimization is the first to need the C library,
# so memset, which the startup files used, is requested here.
env.Append(LINKFLAGS=["-nostartfiles", "-Wl,-u,memset"])
