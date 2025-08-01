#include "Device.hpp"
#include "Device_bus.hpp"
#include "cJSON.h"
#define RAPIDJSON_HAS_STDSTRING 1
#include "global.hpp"
// #include "rapidjson/rapidjson.h"
#include <cstdint>
#include <iostream>
#include <rapidjson/document.h>
#include <string>
#include <vector>

std::vector<std::string> Generic_device::get_methods() {
	start_profiling();
	std::vector<std::string> names;
	bus.send("{\"type\":\"methods\",\"data\":\"" + id + "\"}");
	cJSON *json = bus.read();
	std::cout << cJSON_Print(json) << "\n";
	cJSON_Delete(json);
	end_profiling();
	return names;
}

cJSON *Generic_device::invoke(const char *method_name,
                              std::vector<args_type> args) {
	/*self._write_message({"type": "invoke", "data": {
	    "deviceId": device_id,
	    "name": method_name,
	    "parameters": args
	})*/
	start_profiling();
#if 1
	cJSON *payload = cJSON_CreateObject();
	cJSON_AddStringToObject(payload, "type", "invoke");
	cJSON *data = cJSON_CreateObject();
	cJSON_AddItemToObject(payload, "data", data);
	cJSON_AddStringToObject(data, "deviceId", this->id.c_str());
	cJSON_AddStringToObject(data, "name", method_name);
	cJSON *parameters = cJSON_AddArrayToObject(data, "parameters");

	for (uint32_t i = 0; i < args.size(); i++) {
		args_type argument = args[i];
		if (std::holds_alternative<uint32_t>(argument)) {
			uint32_t number = std::get<uint32_t>(argument);
			cJSON_AddItemToArray(parameters, cJSON_CreateNumber(number));
		} else if (std::holds_alternative<std::string>(argument)) {
			std::string string = std::get<std::string>(argument);
			cJSON_AddItemToArray(parameters,
			                     cJSON_CreateString(string.c_str()));
		} else if (std::holds_alternative<Byte_array>(argument)) {
			Byte_array byte_array = std::get<Byte_array>(argument);
			cJSON *array = cJSON_CreateArray();
			for (uint32_t j = 0; j < byte_array.length; j++) {
				cJSON_AddItemToArray(array, cJSON_CreateNumber(byte_array[j]));
			}
			cJSON_AddItemToArray(parameters, array);
		}
	}
	bus.send(cJSON_PrintUnformatted(payload));
	cJSON_Delete(payload);
#else
	rapidjson::Document doc;
	doc.SetObject();
	doc.AddMember("type", "invoke", doc.GetAllocator());
	rapidjson::Value data(rapidjson::kObjectType);
	doc.AddMember("data", data, doc.GetAllocator());
	data.AddMember("deviceId", this->id, doc.GetAllocator());
	data.AddMember("name", std::string(method_name), doc.GetAllocator());
	rapidjson::Value parameters(rapidjson::kArrayType);
	doc.AddMember("parameters", parameters, doc.GetAllocator());
	for (uint32_t i = 0; i < args.size(); i++) {
		args_type argument = args[i];
		if (std::holds_alternative<uint32_t>(argument)) {
			uint32_t number = std::get<uint32_t>(argument);
			parameters.PushBack(number, doc.GetAllocator());
			// cJSON_AddItemToArray(parameters, cJSON_CreateNumber(number));
		} else if (std::holds_alternative<std::string>(argument)) {
			std::string string = std::get<std::string>(argument);
			rapidjson::Value str(string);
			parameters.PushBack(str, doc.GetAllocator());
			// cJSON_AddItemToArray(parameters,
			//                      cJSON_CreateString(string.c_str()));
		} else if (std::holds_alternative<Byte_array>(argument)) {
			Byte_array byte_array = std::get<Byte_array>(argument);
			// cJSON *array = cJSON_CreateArray();
			rapidjson::Value array(rapidjson::kArrayType);
			for (uint32_t j = 0; j < byte_array.length; j++) {
				// cJSON_AddItemToArray(array,
				// cJSON_CreateNumber(byte_array[j]));
				array.PushBack(byte_array[j], doc.GetAllocator());
			}
			// cJSON_AddItemToArray(parameter1s, array);
			parameters.PushBack(array, doc.GetAllocator());
		}
	}
	std::cout << doc.GetString() << "\n";
	bus.send(doc.GetString());
#endif
	end_profiling();
	cJSON *result = bus.read();
	return result;
}

void Redstone_relay_block::set_bundled_outputs(Side side,
                                               uint32_t outputs[16]) {
	start_profiling();
	std::vector<args_type> args;

	Byte_array output_array = {
		.length = 16,
		.bytes = outputs,
	};
	uint32_t side_number = (uint32_t)side;

	args.push_back(side_number);
	args.push_back(output_array);
#if 0
	std::cout << "side: " << side_number << "\n";
	std::cout << "[";
	for (uint32_t i = 0; i < 16; i++) {
		std::cout << outputs[i];
		if (i != 15)
			std::cout << ", ";
	}
	std::cout << "]\n";
#endif

	cJSON *result = this->invoke("setBundledOutputs", args);

	cJSON_Delete(result);
	end_profiling();
}
