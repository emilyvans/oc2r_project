#include "Device.hpp"
#include "Device_bus.hpp"
#include "cJSON.h"
#include <optional>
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

/*
{
    "name":	"beginExportFile",
    "returnType":	"void",
    "description":	"Begins exporting a file to external data storage. Requires
calls to writeExportFile() to provide data of the exported file and a call to
finishExportFile() to complete the export.\nThis method may error if the device
is currently exporting or importing.", "parameters":	[{ "name":	"name",
            "description":	"the name of the file being exported.",
            "type":	"String"
        }]
}, {
    "name":	"writeExportFile",
    "returnType":	"void",
    "description":	"Appends more data to the currently being exported
file.\nThis method may error if the device is not currently exporting or the
export was interrupted.\n", "parameters":	[{ "name":	"data", "description":
"the contents of the file being exported.", "type":	"byte[]"
        }]
}, {
    "name":	"finishExportFile",
    "returnType":	"void",
    "description":	"Finishes an export. This will prompt present users to
select an external file location for the file being exported. If multiple users
are present, the file is provided to all users.\nThis method may error if the
device is not currently exporting or the export was interrupted.", "parameters":
[]
}, {
    "name":	"requestImportFile",
    "returnType":	"boolean",
    "parameters":	[]
}, {
    "name":	"beginImportFile",
    "returnType":	"ImportedFileInfo",
    "description":	"Begins a file import operation. This will prompt present
users to select an externally stored file for import. If multiple users are
present, the first user to select a file will have their file uploaded. Use the
readImportFile() method to read the contents of the file being imported.\nThis
method may error if the device is currently exporting or importing.",
    "parameters":	[]
}, {
    "name":	"readImportFile",
    "returnType":	"byte[]",
    "description":	"Tries to read some data from a file being imported. Returns
zero length data if no data is available yet. Returns null when no more data is
available.\nThis method may error if the device is not currently importing or
the import was interrupted.", "returnValueDescription":	"Tries to read some data
from a file being imported. Returns zero length data if no data is available
yet. Returns null when no more data is available.\nThis method may error if the
device is not currently importing or the import was interrupted.", "parameters":
[]
}, {
    "name":	"reset",
    "returnType":	"void",
    "description":	"Resets the device and cancels any currently running export
or import operation.", "parameters":	[]
}
*/

void File_import_export::begin_export_file(std::string name) {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("beginExportFile", args);
	std::cout << cJSON_Print(result) << "\n";
	cJSON_Delete(result);
	end_profiling();
}

void File_import_export::write_export_file(std::vector<uint8_t> data) {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("writeExportFile", args);
	std::cout << cJSON_Print(result) << "\n";
	cJSON_Delete(result);
	end_profiling();
}

void File_import_export::finish_export_file() {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("finishExportFile", args);
	std::cout << cJSON_Print(result) << "\n";
	cJSON_Delete(result);
	end_profiling();
}

bool File_import_export::request_import_file() {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("requestImportFile", args);
	bool ans = cJSON_GetObjectItem(result, "data")->type == cJSON_True;
	cJSON_Delete(result);
	end_profiling();
	return ans;
}

File_import_export::Imported_file_info File_import_export::begin_import_file() {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("beginImportFile", args);
	while (cJSON_GetObjectItem(result, "data") == NULL) {
		result = this->invoke("beginImportFile", args);
	}
	cJSON *data = cJSON_GetObjectItem(result, "data");
	Imported_file_info imported_file_info;
	imported_file_info.name =
		cJSON_GetStringValue(cJSON_GetObjectItem(data, "name"));
	imported_file_info.size =
		cJSON_GetNumberValue(cJSON_GetObjectItem(data, "size"));

	cJSON_Delete(result);
	end_profiling();
	return imported_file_info;
}

std::optional<std::vector<uint8_t>> File_import_export::read_import_file() {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("readImportFile", args);
	if (cJSON_GetObjectItem(result, "data") == NULL) {
		end_profiling();
		return std::nullopt;
	}
	std::vector<uint8_t> data;
	// std::cout << cJSON_Print(cJSON_GetObjectItem(result, "data")) << "\n";
	cJSON *byte_json = nullptr;
	cJSON *data_json = cJSON_GetObjectItem(result, "data");
	cJSON_ArrayForEach(byte_json, data_json) {
		data.push_back(cJSON_GetNumberValue(byte_json));
	}
	cJSON_Delete(result);
	end_profiling();
	return data;
}

void File_import_export::reset() {
	start_profiling();
	std::vector<args_type> args;
	cJSON *result = this->invoke("reset", args);
	cJSON_Delete(result);
	end_profiling();
}
