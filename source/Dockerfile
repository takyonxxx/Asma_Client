FROM gcc

WORKDIR /client
COPY . .

RUN apt-get update && apt-get install qt5-qmake qtbase5-dev libmosquitto-dev -y

RUN qmake asmaclient.pro && make
RUN chmod +x docker-entrypoint.sh