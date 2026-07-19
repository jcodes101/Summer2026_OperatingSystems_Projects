FROM ubuntu:22.04

# TODO: Set a working directory for the project
WORKDIR /multi-process-task-scheduler

# TODO: Install the C++ compiler and build tools
RUN apt-get update && apt-get install -y g++ make

# TODO: Copy your source files into the container
COPY . .

# TODO: Compile your scheduler using make
RUN make

# TODO: Set the default command to run your compiled scheduler
ENTRYPOINT ["./scheduler"]