#!/usr/bin/env python3
# Call a method on a beckhoff plc
#
#
from enum import IntEnum
from opcua import Client, ua

class E_LogLevel(IntEnum):
    OFF= 0
    NORMAL= 3


if __name__ == "__main__":
    client = Client("opc.tcp://beckhoffplc:4840/")
    client.connect()
    try:
        idx = client.get_namespace_index("urn:BeckhoffAutomation:Ua:PLC1")
        ua.Variant(int(E_LogLevel.NORMAL), ua.VariantType.Int32)
        method = client.get_node("ns=4;s=mytest.Logger#SetLog")
        parent = method.get_parent()  
        in_args = method.get_child("0:InputArguments").get_value()
        result = parent.call_method(
            method,
            ua.Variant(int(E_LogLevel.NORMAL), ua.VariantType.Int32),
        )
        print("Result:", result)
    finally:
        client.disconnect()


