FROM ubuntu:22.04

RUN apt update && apt install -y gcc build-essential

WORKDIR /app

COPY smokers.c .

RUN gcc -pthread smokers.c -o smokers

CMD ["./smokers"]
