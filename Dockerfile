FROM ubuntu:24.04

# Install dependencies needed for building the project
RUN apt-get update && apt-get install -y \
    build-essential \
    git \
    clang-format \
    cmake \
    doxygen \
    graphviz \
    gcovr \
    clang-tidy \
    libsqlite3-dev \
    zlib1g-dev \
    wget \
    pkg-config \
    libssl-dev \
    libsasl2-dev \
    libmongoc-dev \
    python3 \
    python3-pip \
    adduser \
    python3-full \
    libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*

# Install pip to run scripts
RUN pip3 install --no-cache-dir --break-system-packages posix_ipc rich

# MongoDB
# C Driver
RUN git clone https://github.com/mongodb/mongo-c-driver.git \
    && cd mongo-c-driver \
    && git checkout 1.26.1 \
    && python3 build/calc_release_version.py > VERSION_CURRENT \
    && cmake -S . -B build -DENABLE_AUTOMATIC_INIT_AND_CLEANUP=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
    && cmake --build build --target install -j"$(nproc)"

# C++ Driver
RUN git clone https://github.com/mongodb/mongo-cxx-driver.git \
    && cd mongo-cxx-driver \
    && git checkout r3.10.1 \
    && cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_STANDARD=17 \
        -DCMAKE_INSTALL_PREFIX=/usr/local \
        -DCMAKE_PREFIX_PATH=/usr/local \
    && cmake --build build --target install -j"$(nproc)" \
    && ldconfig

# Install Prometheus C++ client library
RUN git clone https://github.com/jupp0r/prometheus-cpp.git /tmp/prometheus-cpp \
    && cd /tmp/prometheus-cpp \
    && git submodule update --init --recursive \
    && cmake -B build \
        -DBUILD_SHARED_LIBS=ON \
        -DENABLE_PUSH=OFF \
        -DENABLE_COMPRESSION=OFF \
    && cmake --build build --target install -j"$(nproc)" \
    && cd .. && rm -rf prometheus-cpp \
    && ldconfig

# Set the working directory
WORKDIR /Last_of_Us_System

# Copy the entire project into the container
COPY . /Last_of_Us_System

#build the project with coverage enabled
RUN cmake -S . -B build \
    -DENABLE_COVERAGE=ON \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH=/usr/local \
    -DCMAKE_MODULE_PATH=/usr/local/lib/cmake \
    .

#compile the project
RUN cmake --build build -- -j$(nproc)

RUN apt-get install -y adduser

# Clean up APT cache to reduce image size
RUN rm -rf /var/lib/apt/lists/*

#create necessary directories and a non-root user to run the server
RUN addgroup --system serveruser && adduser --system --ingroup serveruser --no-create-home --shell /usr/sbin/nologin serveruser

RUN chown -R serveruser:serveruser /Last_of_Us_System

RUN mkdir -p /Last_of_Us_System/var/lib /Last_of_Us_System/var/logs /Last_of_Us_System/var/run \
&& chown -R serveruser:serveruser /Last_of_Us_System/var /Last_of_Us_System/etc 

USER serveruser

CMD ["build/bin/server"]