#pragma once
#include <string>
#include "open62541.h"

typedef enum {
		MY_ENUM_IDLE = 0,
		MY_ENUM_RUNNING = 1,
		MY_ENUM_ERROR = 2
} MyEnum;

#define MAX_CUSTOM_ENUMS 16


class UaServer
{
		public:
				UaServer() ;
				void run() ;
				bool addNode( UA_NodeId parentNodeId, std::string name, UA_DataType& type ) ;
				bool addType(UA_DataType& type, UA_NodeId* id);
				bool createFolder(std::string name, UA_NodeId& folderNodeId);

				static UA_StatusCode readState(
						UA_Server *server, 
						const UA_NodeId *sessionId, 
						void *sessionContext,
						const UA_NodeId *nodeId, 
						void *nodeContext, 
						UA_Boolean sourceTimeStamp,
						const UA_NumericRange *range, 
						UA_DataValue *dataValue
				);
		private:
				UA_StatusCode add_enum_strings_property(
								UA_NodeId parent, 
								const char **strings, 
								size_t no
				);
				UA_StatusCode add_enum_values_property(
								UA_NodeId parent, 
								const int *values,
								const char **strings, 
								size_t no
				); 

				UA_StatusCode add_new_enum(
								const char *name, 
								const int *values,
								const char **strings, 
								size_t no, 
								UA_NodeId *outTypeId,
								const UA_DataType **outRuntimeType
				);

		private:
				UA_Server *server;
				UA_DataType g_enumTypes[MAX_CUSTOM_ENUMS];
				size_t g_enumTypeCount = 0;
				UA_DataTypeArray g_customTypeArray = {NULL, 0, NULL, false};
				const UA_DataType *g_lastEnumRuntimeType = NULL;
};
