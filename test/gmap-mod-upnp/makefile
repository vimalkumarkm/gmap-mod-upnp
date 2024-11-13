include ../test_defines.mk

TARGET = run_test
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o))) 

include ../test_targets.mk

WRAP_FUNC=-Wl,--wrap=

MOCK_WRAP = gmap_query_open_ext_2

LDFLAGS += -g $(addprefix $(WRAP_FUNC),$(MOCK_WRAP))
