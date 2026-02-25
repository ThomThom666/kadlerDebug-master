Import("env")
import os
import shutil
 
def post_build_action(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    project_dir = env.subst("$PROJECT_DIR")
 
    firmware_elf = os.path.join(build_dir, "firmware.elf")
    firmware_bin = os.path.join(build_dir, "firmware.bin")
    root_bin = os.path.join(project_dir, "firmware.bin")
 
    # Build the .bin from .elf
    cmd = f'{env.subst("$OBJCOPY")} -O binary "{firmware_elf}" "{firmware_bin}"'
    print("📦 Creating .bin file...")
    if env.Execute(cmd) == 0:
        print("✅ .bin file created at:", firmware_bin)
 
        # Copy to project root
        shutil.copyfile(firmware_bin, root_bin)
        print("📤 .bin file copied to project root:", root_bin)
    else:
        print("❌ Failed to create .bin file")
 
env.AddPostAction("buildprog", post_build_action)