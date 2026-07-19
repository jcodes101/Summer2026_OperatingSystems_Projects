FROM ubuntu:22.04

# TODO: Set a working directory for the project
WORKDIR /thread-pool-file-processor

# TODO: Install the C++ compiler and build tools
RUN apt-get update && apt-get install -y g++ make

# TODO: Copy your source files into the container
COPY . .

# TODO: Compile your processor using make
RUN make

# TODO: Set the default command to run your compiled processor
CMD ["./processor"]