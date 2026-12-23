import os
env = SConscript("deps/godot-cpp/SConstruct", {"api_version":"4.8"})
env.Append(CPPPATH=["native/core","native/extension"])
out="game/bin/libmmo" + env["suffix"] + env["SHLIBSUFFIX"]
Default(env.SharedLibrary(out, source=Glob("native/core/*.cpp")+Glob("native/encounter/*.cpp")+Glob("native/combat/*.cpp")+Glob("native/items/*.cpp")+Glob("native/economy/*.cpp")+Glob("native/arena/*.cpp")+Glob("native/regions/*.cpp")+Glob("native/creatures/*.cpp")+Glob("native/services/*.cpp")+Glob("native/characters/*.cpp")+Glob("native/facilities/*.cpp")+Glob("native/extension/*.cpp")))
