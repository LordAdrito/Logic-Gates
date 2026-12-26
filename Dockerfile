FROM gcc:16

WORKDIR /app
COPY . .

RUN g++ -std=c++23 -O2 server.cpp engine.cpp commands.cpp format.cpp -o server


EXPOSE 8080
CMD ["./server"]
