import sys
from google.protobuf.compiler import plugin_pb2 as plugin
from google.protobuf.descriptor_pb2 import FileDescriptorProto

def process_file(file: FileDescriptorProto) -> str:
    """Process a file and generate code."""
    # This is where you'd implement your code generation logic
    # For now, we'll just return a simple template
    output = f"// Generated from {file.name}\n\n"

    # Add your generation logic here based on the FileDescriptorProto
    # You can access services, messages, enums, etc.

    return output


def main():
    # Read the serialized CodeGeneratorRequest from stdin
    data = sys.stdin.buffer.read()

    # Parse the request
    request = plugin.CodeGeneratorRequest()
    request.ParseFromString(data)

    # Create a response
    response = plugin.CodeGeneratorResponse()

    # Process each file
    for proto_file in request.proto_file:
        # Generate code for each file
        content = process_file(proto_file)

        # Add the generated file to the response
        file = response.file.add()
        file.name = proto_file.name.replace('.proto', '.napi.cpp')  # Example output filename
        file.content = content

    # Write the serialized CodeGeneratorResponse to stdout
    sys.stdout.buffer.write(response.SerializeToString())


if __name__ == '__main__':
    main()
