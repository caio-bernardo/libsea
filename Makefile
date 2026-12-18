
BUILD := build

doc:
	doxygen Doxyfile

clean:
	rm -rf $(BUILD)
