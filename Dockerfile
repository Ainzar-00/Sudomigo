# ─────────────────────────────────────────
# Stage 1: Build the C++ shared library
# ─────────────────────────────────────────
FROM debian:bookworm-slim AS cpp-builder

RUN apt-get update && apt-get install -y \
    git cmake g++ make \
    default-jdk \
    && rm -rf /var/lib/apt/lists/*

# Clone and build tdoku
RUN git clone https://github.com/t-dillon/tdoku.git /tdoku
WORKDIR /tdoku
RUN ./BUILD.sh

# Copy our JNI source files
COPY cpp/sudoku_generator.h .
COPY cpp/sudoku_generator.cpp .
COPY cpp/SudokuGeneratorJni.cpp .

# Compile the shared library
RUN g++ -std=c++17 -shared -fPIC -O2 \
    -I./include \
    -I./src \
    -I/usr/lib/jvm/java-21-openjdk-amd64/include \
    -I/usr/lib/jvm/java-21-openjdk-amd64/include/linux \
    -o libsudoku_generator.so \
    sudoku_generator.cpp \
    SudokuGeneratorJni.cpp \
    build/libtdoku_static.a

# ─────────────────────────────────────────
# Stage 2: Build the Spring Boot jar
# ─────────────────────────────────────────
FROM gradle:8.5-jdk21 AS spring-builder

WORKDIR /app
COPY . .

# Copy the .so into resources before building
COPY --from=cpp-builder /tdoku/libsudoku_generator.so \
     src/main/resources/native/libsudoku_generator.so

# Build the jar (skip tests since .so is Linux-only)
RUN gradle bootJar --no-daemon -x test

# ─────────────────────────────────────────
# Stage 3: Final runtime image
# ─────────────────────────────────────────
FROM eclipse-temurin:21-jre-jammy

WORKDIR /app

COPY --from=spring-builder /app/build/libs/*.jar app.jar

EXPOSE 8080

ENTRYPOINT ["java", "-jar", "app.jar"]