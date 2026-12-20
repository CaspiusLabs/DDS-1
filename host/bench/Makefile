# DDS-1 host benchmark of the fm1_open DX7 engine.
FM1 ?= ../../third_party/fm1_open
CC ?= cc
CFLAGS ?= -O2
CFLAGS += -std=gnu11 -DFM1_HOST_TEST -ffunction-sections -fdata-sections \
  -I$(FM1)/web/synth -I$(FM1)/third_party/synth -I$(FM1)/app -I$(FM1)/app/synth \
  -I$(FM1)/sdk/include
LDFLAGS += -Wl,--gc-sections
SRC = dx7_bench.c \
  $(FM1)/web/synth/dx7synth.c $(FM1)/web/synth/dx7note.c $(FM1)/web/synth/dx7core.c \
  $(FM1)/web/synth/dx7env.c $(FM1)/web/synth/dx7lfo.c $(FM1)/web/synth/dx7pitchenv.c \
  $(FM1)/web/synth/dx7math.c $(FM1)/web/synth/fixed.c $(FM1)/web/synth/adsr.c \
  $(FM1)/app/fm_factory.c $(FM1)/app/fm_library.c

dx7_bench: $(SRC)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS) -lm

# Cross-compile check of the engine for the STM32H743 core (objects only, no link).
M7_CC ?= arm-none-eabi-gcc
M7_FLAGS = -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -O2 \
  -std=gnu11 -DFM1_HOST_TEST -ffunction-sections -fdata-sections \
  -I$(FM1)/web/synth -I$(FM1)/third_party/synth -I$(FM1)/app -I$(FM1)/app/synth \
  -I$(FM1)/sdk/include
ENGINE = $(filter $(FM1)/web/synth/%,$(SRC))
M7_OBJ = $(patsubst $(FM1)/web/synth/%.c,build-m7/%.o,$(ENGINE))

build-m7/%.o: $(FM1)/web/synth/%.c
	@mkdir -p build-m7
	$(M7_CC) $(M7_FLAGS) -c $< -o $@

m7-check: $(M7_OBJ)
	arm-none-eabi-size -t $(M7_OBJ)

clean:
	rm -f dx7_bench
	rm -rf build-m7
.PHONY: clean m7-check
