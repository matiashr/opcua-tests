#include "uaserver.h"
#include <string>

UaServer::UaServer() 
{
		server = UA_Server_new();
		UA_ServerConfig_setDefault(UA_Server_getConfig(server));
		UA_DataType t;
		UA_NodeId id;
		addType(t, &id);
		UA_NodeId folderNodeId;
		createFolder("MyFolder",folderNodeId);
		addNode(folderNodeId, "State", t);
}

void UaServer::run() 
{
		UA_StatusCode retval = UA_Server_runUntilInterrupt(server);
		UA_Server_delete(server);
}

bool UaServer::addNode( UA_NodeId parentNodeId, std::string name, UA_DataType& type ) 
{
		UA_VariableAttributes vAttr = UA_VariableAttributes_default;
		vAttr.displayName = UA_LOCALIZEDTEXT("en-US", name.data() );
		vAttr.dataType = type.typeId;

		UA_DataSource ds;
		ds.read = readState;
		ds.write = NULL;

		UA_NodeId varNodeId;
		UA_StatusCode st =  UA_Server_addDataSourceVariableNode(server,
						UA_NODEID_STRING(1, name.data()),
						parentNodeId,
						UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
						UA_QUALIFIEDNAME(1, name.data() ),
						UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
						vAttr,
						ds,
						this,
						&varNodeId);
		printf("add State status: %s\n", UA_StatusCode_name(st));
		return true;
}

bool UaServer::addType(UA_DataType& type, UA_NodeId* id)
{
		int values[] = {0, 1, 2};
		const char *strings[] = {"IDLE", "RUNNING", "ERROR"};
		const UA_DataType *runtimeType = NULL;
		UA_StatusCode st = add_new_enum("MyEnum", values, strings, 3, id, &runtimeType);
		if(st != UA_STATUSCODE_GOOD) {
				return false;
		}
		g_lastEnumRuntimeType = runtimeType;
		if(runtimeType)
			type = *runtimeType;
		return true;
}

bool UaServer::createFolder(std::string name, UA_NodeId& folderNodeId)
{
		UA_ObjectAttributes folderAttr = UA_ObjectAttributes_default;
		folderAttr.displayName = UA_LOCALIZEDTEXT("en-US", name.data() );
		UA_StatusCode st = UA_Server_addObjectNode(server,
						UA_NODEID_STRING(1, name.data()),
						UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
						UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
						UA_QUALIFIEDNAME(1, name.data()),
						UA_NODEID_NUMERIC(0, UA_NS0ID_FOLDERTYPE),
						folderAttr,
						NULL,
						&folderNodeId);
		if(st != UA_STATUSCODE_GOOD) {
				UA_Server_delete(server);
				return false;
		}
		return true;
}

UA_StatusCode UaServer::readState(UA_Server *server, 
				const UA_NodeId *sessionId, 
				void *sessionContext,
				const UA_NodeId *nodeId, 
				void *nodeContext, 
				UA_Boolean sourceTimeStamp,
				const UA_NumericRange *range, 
				UA_DataValue *dataValue) 
{
		UaServer* self = (UaServer*)nodeContext;
		UA_Int32 value = MY_ENUM_RUNNING;
		UA_Variant_setScalarCopy(&dataValue->value, &value, self->g_lastEnumRuntimeType);
		dataValue->hasValue = true;
		return UA_STATUSCODE_GOOD;
}

UA_StatusCode UaServer::add_enum_strings_property(UA_NodeId parent, const char **strings, size_t no) 
{
		UA_LocalizedText enumStrings[no];
		for(size_t i = 0; i < no; i++) {
				enumStrings[i] = UA_LOCALIZEDTEXT("en-US", (char*)strings[i]);
		}

		UA_VariableAttributes attr = UA_VariableAttributes_default;
		attr.displayName = UA_LOCALIZEDTEXT("en-US", "EnumStrings");
		attr.dataType = UA_TYPES[UA_TYPES_LOCALIZEDTEXT].typeId;
		attr.valueRank = 1;
		UA_UInt32 dims[1] = {(UA_UInt32)no};
		attr.arrayDimensions = dims;
		attr.arrayDimensionsSize = 1;
		UA_Variant_setArrayCopy(&attr.value, enumStrings, no, &UA_TYPES[UA_TYPES_LOCALIZEDTEXT]);

		UA_NodeId propId;
		return UA_Server_addVariableNode(server,
						UA_NODEID_NULL,
						parent,
						UA_NODEID_NUMERIC(0, UA_NS0ID_HASPROPERTY),
						UA_QUALIFIEDNAME(0, "EnumStrings"),
						UA_NODEID_NUMERIC(0, UA_NS0ID_PROPERTYTYPE),
						attr,
						NULL,
						&propId);
}

UA_StatusCode UaServer::add_enum_values_property(UA_NodeId parent, 
												const int *values,
												const char **strings, 
												size_t no) 
{
		UA_EnumValueType enumValues[no];
		for(size_t i = 0; i < no; i++) {
				UA_EnumValueType_init(&enumValues[i]);
				enumValues[i].value = values[i];
				enumValues[i].displayName = UA_LOCALIZEDTEXT("en-US", (char*)strings[i]);
		}

		UA_VariableAttributes attr = UA_VariableAttributes_default;
		attr.displayName = UA_LOCALIZEDTEXT("en-US", "EnumValues");
		attr.dataType = UA_TYPES[UA_TYPES_ENUMVALUETYPE].typeId;
		attr.valueRank = 1;

		UA_UInt32 dims[1] = {(UA_UInt32)no};
		attr.arrayDimensions = dims;
		attr.arrayDimensionsSize = 1;
		UA_Variant_setArrayCopy(&attr.value, enumValues, no, &UA_TYPES[UA_TYPES_ENUMVALUETYPE]);

		UA_NodeId propId;
		return UA_Server_addVariableNode(server,
						UA_NODEID_NULL,
						parent,
						UA_NODEID_NUMERIC(0, UA_NS0ID_HASPROPERTY),
						UA_QUALIFIEDNAME(0, "EnumValues"),
						UA_NODEID_NUMERIC(0, UA_NS0ID_PROPERTYTYPE),
						attr,
						NULL,
						&propId);
}

UA_StatusCode UaServer::add_new_enum( const char *name, 
									  	 const int *values,
									  	 const char **strings, 
									  	 size_t no, 
									  	 UA_NodeId *outTypeId,
									  	 const UA_DataType **outRuntimeType) 
{
		if(!server || !name || !values || !strings || no == 0 || g_enumTypeCount >= MAX_CUSTOM_ENUMS) {
				return UA_STATUSCODE_BADINVALIDARGUMENT;
		}

		char typeIdString[256];
		int n = snprintf(typeIdString, sizeof(typeIdString), "#Type|%s", name);
		if(n <= 0 || (size_t)n >= sizeof(typeIdString))
				return UA_STATUSCODE_BADINVALIDARGUMENT;

		UA_DataTypeAttributes attr = UA_DataTypeAttributes_default;
		attr.displayName = UA_LOCALIZEDTEXT("en-US", (char*)name);

		UA_NodeId enumTypeId;
		UA_StatusCode st = UA_Server_addDataTypeNode(server,
						UA_NODEID_STRING(1, typeIdString),
						UA_NODEID_NUMERIC(0, UA_NS0ID_ENUMERATION),
						UA_NODEID_NUMERIC(0, UA_NS0ID_HASSUBTYPE),
						UA_QUALIFIEDNAME(1, (char*)name),
						attr,
						NULL,
						&enumTypeId);
		if(st != UA_STATUSCODE_GOOD)
				return st;

		UA_DataType *rt = &g_enumTypes[g_enumTypeCount++];
		memset(rt, 0, sizeof(*rt));
		rt->typeId = enumTypeId;
		rt->memSize = (UA_UInt16)sizeof(UA_Int32);
		rt->typeKind = UA_DATATYPEKIND_ENUM;
		rt->pointerFree = true;
		rt->overlayable = true;
		rt->membersSize = 0;
		rt->members = NULL;

		g_customTypeArray.types = g_enumTypes;
		g_customTypeArray.typesSize = g_enumTypeCount;
		UA_Server_getConfig(server)->customDataTypes = &g_customTypeArray;

		st = add_enum_strings_property( enumTypeId, strings, no);
		if(st != UA_STATUSCODE_GOOD)
				return st;

		st = add_enum_values_property( enumTypeId, values, strings, no);
		if(st != UA_STATUSCODE_GOOD)
				return st;

		if(outTypeId)
				*outTypeId = enumTypeId;
		if(outRuntimeType)
				*outRuntimeType = rt;
		return UA_STATUSCODE_GOOD;
}

