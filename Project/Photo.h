#pragma once

#include <iostream>
#include <vector>
#include <tuple>

#include <tbb/concurrent_vector.h>

using namespace std;
using namespace tbb;

class Photo
{
private:
	unsigned char* image;
	unsigned char* gray_image;
	unsigned char* edges;
	vector<vector<int>> accumulator;
	concurrent_vector<tuple<int, int, int>> lines;
	int line_counter;
	const char* location;
	int width;
	int height;
	int channels;
	string type;

public:
	// constructors
	Photo() = default;
	Photo(const char * new_location);
	Photo(const char* new_location, string type);

	// serial methods
	void convert_to_grayscale_serial();

	void detect_edges_serial();

	void hough_transformation_serial();

	void detect_lines_serial();

	// parallel methods
	void convert_to_grayscale_parallel();

	void detect_edges_parallel();

	void hough_transformation_parallel();

	void detect_lines_parallel();

	// helper methods
	void set_gray_image(unsigned char* new_gray_image);

	void set_edges(unsigned char* new_edges);

	string get_type();

	void draw_lines();

	void draw_pixel(int x1, int y1, int x2, int y2);
};

