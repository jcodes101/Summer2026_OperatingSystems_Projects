FROM ubuntu:22.04

# TODO: Set a working directory for the project
WORKDIR /single-node-file-system

# TODO: Install the C++ compiler and build tools
RUN apt-get update && apt-get install -y g++ make

# TODO: Copy your source files into the container
COPY . .

# TODO: Compile your file system and the shell client using make
RUN make

# TODO: Set the default command to run the shell client
CMD ["./fs_shell"]