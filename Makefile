# Makefile for Segmented + Paged Simulator

CXX = g++
CXXFLAGS = -std=c++17 -Wall

all: seg_paged_sim

seg_paged_sim: seg_paged_sim.cpp
	$(CXX) $(CXXFLAGS) -o seg_paged_sim seg_paged_sim.cpp

run: seg_paged_sim
	./seg_paged_sim

clean:
	rm -f seg_paged_sim
