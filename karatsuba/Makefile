CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
SANFLAGS := -std=c++20 -O1 -g -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -fsanitize=address,undefined

CORE := limb_buffer.cpp multiply.cpp karatsuba.cpp

.PHONY: all test san bench clean

all: test_limb_buffer test_multiply test_karatsuba bench_karatsuba

test_limb_buffer: limb_buffer.cpp test_limb_buffer.cpp limb_buffer.hpp
	$(CXX) $(CXXFLAGS) limb_buffer.cpp test_limb_buffer.cpp -o $@

test_multiply: limb_buffer.cpp multiply.cpp test_multiply.cpp limb_buffer.hpp multiply.hpp ADS_metrics.hpp
	$(CXX) $(CXXFLAGS) limb_buffer.cpp multiply.cpp test_multiply.cpp -o $@

test_karatsuba: $(CORE) test_karatsuba.cpp limb_buffer.hpp multiply.hpp karatsuba.hpp ADS_metrics.hpp
	$(CXX) $(CXXFLAGS) $(CORE) test_karatsuba.cpp -o $@

bench_karatsuba: $(CORE) bench_karatsuba.cpp limb_buffer.hpp multiply.hpp karatsuba.hpp ADS_metrics.hpp
	$(CXX) $(CXXFLAGS) -DBENCH_FLAGS='"$(CXXFLAGS)"' $(CORE) bench_karatsuba.cpp -o $@

test: test_limb_buffer test_multiply test_karatsuba
	./test_limb_buffer
	./test_multiply
	./test_karatsuba

bench: bench_karatsuba
	./bench_karatsuba bench.csv

san:
	$(CXX) $(SANFLAGS) limb_buffer.cpp test_limb_buffer.cpp -o test_limb_buffer_san
	$(CXX) $(SANFLAGS) limb_buffer.cpp multiply.cpp test_multiply.cpp -o test_multiply_san
	$(CXX) $(SANFLAGS) $(CORE) test_karatsuba.cpp -o test_karatsuba_san
	./test_limb_buffer_san
	./test_multiply_san
	./test_karatsuba_san

clean:
	rm -f test_limb_buffer test_multiply test_karatsuba bench_karatsuba test_limb_buffer_san test_multiply_san test_karatsuba_san
