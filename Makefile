# ***
# SPDX-FileCopyrightText: 2026 Stagelab Coop SCCL
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileContributor: Ion Reguera <ion@stagelab.coop>
# ***
#Compiler, compiler flags and linker flags
CXX = g++
CXXFLAGS = -Wall -Werror -Wextra -std=c++17 -O3 -fPIC -g -I /usr/include/rtmidi
LDFLAGS =  -fsanitize=address
LBLIBS = -lpthread -lrtmidi -lasound

#PREFIX is environment variable, but if it is not set, then set default value
ifeq ($(prefix),)
    prefix := /usr/local
endif

# Version ids
MAJOR := 0
MINOR := 1
VERSION := $(MAJOR).$(MINOR)

NAME := mtcmaster
SRC := $(wildcard *.cpp)
INC := $(wildcard *.h)
OBJ := $(SRC:.cpp=.o)

.PHONY: clean install all race-test

all: lib

lib: lib$(NAME).so lib$(NAME).so.$(MAJOR)

lib$(NAME).so: lib$(NAME).so.$(VERSION)
	ln -sf lib$(NAME).so.$(VERSION) lib$(NAME).so

lib$(NAME).so.$(MAJOR): lib$(NAME).so.$(VERSION)
	ln -sf lib$(NAME).so.$(VERSION) lib$(NAME).so.$(MAJOR)

lib$(NAME).so.$(VERSION): $(OBJ)
	$(CXX) -shared -Wl,-soname,lib$(NAME).so.$(MAJOR) $(OBJ) -o $@ $(LBLIBS)

# Needs a machine with an ALSA sequencer (/dev/snd/seq). Not called "test" or
# "check": debhelper would run it in the package build, where there is none.
# Sends nothing: see tests/test_connection.py --send.
race-test: lib tests/connect_shim.so
	python3 tests/test_connection.py

tests/connect_shim.so: tests/connect_shim.c
	$(CC) -Wall -Werror -Wextra -shared -fPIC $< -o $@ -ldl -lasound

clean:
	rm -rf ${OBJ} lib$(NAME).so.$(VERSION) lib$(NAME).so.$(MAJOR) lib$(NAME).so tests/connect_shim.so



install: lib
	install -d $(DESTDIR)$(prefix)/lib/
	install -m 644 lib$(NAME).so.$(VERSION) $(DESTDIR)$(prefix)/lib/
	ldconfig -n $(DESTDIR)$(prefix)/lib/

