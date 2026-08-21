# ============================================================
# Makefile - Hospital Patient Record System backend
# Builds one small executable per operation (register_patient,
# search_patient, list_patients, update_patient, delete_patient,
# flag_critical, discharge_patient). FastAPI (dev-server/app.py)
# runs these as subprocesses, feeding JSON on stdin and reading
# JSON back from stdout.
#
# No external libraries required (Firebase/libcurl removed -
# all storage is the local encrypted flat file data/patients.dat).
# ============================================================

MAKEFLAGS += -r
.SUFFIXES:

CC = gcc
CFLAGS = -Wall -Wextra -std=c11

COMMON_SRCS = common.c encryption.c cJSON.c
COMMON_OBJS = $(COMMON_SRCS:.c=.o)

PROGRAMS = register_patient search_patient list_patients update_patient \
           delete_patient flag_critical discharge_patient

ifeq ($(OS),Windows_NT)
    EXE = .exe
else
    EXE =
endif

TARGETS = $(addsuffix $(EXE),$(PROGRAMS))

all: $(TARGETS)

%$(EXE): %.o $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGETS)

.PRECIOUS: %.o
.PHONY: all clean
