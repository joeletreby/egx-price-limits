# ffp-contract=off keeps the arithmetic identical in both languages.
CXXFLAGS ?= -O3 -std=c++20 -Wall -Wextra -Wpedantic -ffp-contract=off

all: egx_price_limits_cpp egx_price_limits_rs
egx_price_limits_cpp: $(wildcard cpp/*)
	$(CXX) $(CXXFLAGS) cpp/main.cpp -o $@
egx_price_limits_rs: $(wildcard rust/src/*)
	cd rust && cargo build --release -q && cp target/release/egx-price-limits ../egx_price_limits_rs
results: egx_price_limits_cpp
	./egx_price_limits_cpp run results
	python3 scripts/plot.py
# Unit tests in each language, then both programs must print exactly the same numbers.
test: all
	./egx_price_limits_cpp test
	cd rust && cargo test --release -q
	./egx_price_limits_cpp check > /tmp/egx_price_limits_cpp.txt
	./egx_price_limits_rs check > /tmp/egx_price_limits_rs.txt
	diff /tmp/egx_price_limits_cpp.txt /tmp/egx_price_limits_rs.txt && echo "C++ and Rust agree"
clean:
	rm -rf egx_price_limits_cpp egx_price_limits_rs rust/target
.PHONY: all results test clean
