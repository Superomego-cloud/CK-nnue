import json, os, sys

spec = None

if(len(sys.argv) != 2):
    print("Invalid amount of arguments. Please pass your build JSON spec.")
    exit(1)

try:
    with open(sys.argv[1], "r") as f:
        spec = json.load(f)

except FileNotFoundError:
    print("Error: No build specification found.")
    exit(1)
except Exception as e:
    print(f"Error: {e.args}")

def build(dct: dict):

    with open("CMakeLists.txt", "w+") as f:
        
        f.write("cmake_minimum_required(VERSION 3.25)\n\n" + \
                "project(check_kerr C ASM)\n\n")

        def build_exec(gdct, dct, dr):
            for k in dct:
                if k != '.':
                    build_exec(gdct, dct[k], dr + k + "/")
                else:
                    for exec in dct[k]:

                        exc_n = exec["fname"]

                        f.write(f"add_executable({exc_n})\n")
                        
                        if exec.get("out_dir", None) is None:
                            f.write(f"set_target_properties({exc_n} PROPERTIES RUNTIME_OUTPUT_DIRECTORY " + \
                                    "${CMAKE_BINARY_DIR}/../bin/" + gdct.get("out_dir", "") + dr + ")\n\n" )
                        else:
                            f.write(f"set_target_properties({exc_n} PROPERTIES RUNTIME_OUTPUT_DIRECTORY " + \
                                "${CMAKE_BINARY_DIR}/../bin/" + gdct.get("out_dir", "") + exec["out_dir"] + ")\n\n" )

                        f.write("target_sources(\n" + \
                        f"\t{exc_n}\n" + \
                        "\tPRIVATE\n" + "".join(f"\t\t{gdct["source_dir"]}{f}\n" for f in gdct["dependencies"]) + \
                        f"\t\t{gdct["source_dir"]}{dr}{exc_n}.c\n)\n\n")

                        if exec.get("debug", False): flags = ["-g"] + gdct.get("flags_debug", gdct.get("flags", []))
                        else: flags = gdct.get("flags", [])
                        
                        f.write(f"target_compile_options({exc_n} PRIVATE {" ".join(flags)})\n")
                        f.write(f"target_link_libraries({exc_n} m)\n\n")

        build_exec(dct, dct["executables"], "")

build(spec)
os.system("./comp.sh")