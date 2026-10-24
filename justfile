# build docker
build_debug:
    docker build . -f dockerfiles/build_debug --build-arg WARTHOG_COMMIT=$(shell git rev-parse --short HEAD) -t warthog_debug
