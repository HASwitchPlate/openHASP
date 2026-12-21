Import("env", "projenv")

import os

from SCons.Script import AlwaysBuild

# Embed the default openHASP TTF font in the Linux SDL executable
import os

build_dir = env.subst("$BUILD_DIR")
font_source = os.path.abspath("data/openhasp.ttf")
font_asm = os.path.join(build_dir, "openhasp_ttf.S")

os.makedirs(build_dir, exist_ok=True)

with open(font_asm, "w") as f:
    f.write("""
.section .rodata
.global _binary_data_openhasp_ttf_start
.global _binary_data_openhasp_ttf_end
_binary_data_openhasp_ttf_start:
.incbin "{}"
_binary_data_openhasp_ttf_end:

.section .note.GNU-stack,"",@progbits
""".format(font_source))

font_object = env.Object(
    target=os.path.join(build_dir, "openhasp_ttf"),
    source=font_asm
)

env.Append(LINKFLAGS=[font_object[0]])
env.Depends(
    env.subst("$BUILD_DIR/${PROGNAME}"),
    font_object
)
# Override unused upload to execute compiled binary
AlwaysBuild(env.Alias("build", "$BUILD_DIR/${PROGNAME}", "$BUILD_DIR/${PROGNAME}"))

env.AddTarget(
    name="execute",
    dependencies="$BUILD_DIR/${PROGNAME}",
    actions="$BUILD_DIR/${PROGNAME}",
    title="Execute",
    description="Build and execute",
    group="General"
)