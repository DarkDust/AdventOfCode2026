DAYS := $(patsubst %/,%,$(wildcard day*/))

.PHONY: all $(DAYS)
all: $(DAYS)

$(DAYS):
	$(MAKE) -C $@
