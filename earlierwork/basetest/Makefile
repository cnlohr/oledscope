all : sintable.h flash

TARGET:=basetest
TARGET_MCU?=CH32V003

sintable.h : sintablegen
ifeq ($(OS),Windows_NT)
	sintablegen.exe > sintable.h
else
	./sintablegen > sintable.h
endif

sintablegen : sintablegen.c
	gcc -o $@ $^ -lm

include ../../rv003usb/ch32fun/ch32fun/ch32fun.mk

flash : cv_flash
clean : cv_clean
	rm -rf sintable.h sintablegen


