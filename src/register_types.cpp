#include "register_types.h"

#include <gdextension_interface.h>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "api/battle_configuration.h"
#include "api/battle_context.h"
#include "api/battle_result.h"
#include "api/entity.h"
#include "api/gas_error.h"
#include "api/gas_interpreter.h"
#include "api/gas_interpreter_config.h"
#include "api/gas_profiler.h"
#include "api/gas_profiler_snapshot.h"
#include "api/gas_result.h"

using namespace godot;

void initialize_gas_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	GDREGISTER_CLASS(GASError);
	GDREGISTER_CLASS(GASResult);
	GDREGISTER_CLASS(GASProfilerSnapshot);
	GDREGISTER_CLASS(GASProfiler);
	GDREGISTER_CLASS(GASInterpreterConfig);
	GDREGISTER_CLASS(GASInterpreter);
	GDREGISTER_CLASS(Entity);
	GDREGISTER_CLASS(BattleConfiguration);
	GDREGISTER_CLASS(BattleResult);
	GDREGISTER_CLASS(BattleContext);
}

void uninitialize_gas_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
}

extern "C" {
GDExtensionBool GDE_EXPORT gas_library_init(
		GDExtensionInterfaceGetProcAddress p_get_proc_address,
		GDExtensionClassLibraryPtr p_library,
		GDExtensionInitialization *r_initialization) {
	godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
	init_obj.register_initializer(initialize_gas_module);
	init_obj.register_terminator(uninitialize_gas_module);
	init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
	return init_obj.init();
}
}
