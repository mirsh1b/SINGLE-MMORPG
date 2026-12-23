#include "world_bridge.hpp"
#include <godot_cpp/godot.hpp>
using namespace godot;
namespace {
void initialize(ModuleInitializationLevel level){
    if(level==MODULE_INITIALIZATION_LEVEL_SCENE)ClassDB::register_class<WorldBridge>();
}
void terminate(ModuleInitializationLevel){}
}
extern "C" GDExtensionBool GDE_EXPORT mmo_library_init(
    GDExtensionInterfaceGetProcAddress addr, GDExtensionClassLibraryPtr library,
    GDExtensionInitialization* init){
    GDExtensionBinding::InitObject object(addr,library,init);
    object.register_initializer(initialize);
    object.register_terminator(terminate);
    object.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return object.init();
}
