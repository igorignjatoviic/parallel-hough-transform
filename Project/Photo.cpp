#define _CRT_SECURE_NO_WARNINGS

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <filesystem>
#include <chrono>

#include <tbb/blocked_range.h>
#include <tbb/parallel_for.h>

#include "Photo.h"

string OUTPUT_PARALLEL_DIR = "./resources/output_parallel/";
string OUTPUT_SERIAL_DIR = "./resources/output_serial/";

constexpr int THRESHOLD = 200;
constexpr int LINE_THRESHOLD = 100;
constexpr int EDGE = 255;
constexpr int NOT_EDGE = 0;
constexpr int THETA_SIZE = 180;
constexpr double PI = 3.14;

Photo::Photo(const char * new_location) : location(new_location), line_counter(0) {
	if (!filesystem::exists(this->location))
	{
		cout << "FILE DOES NOT EXIST." << endl;
		return;
	}

	auto start = chrono::high_resolution_clock::now();

	this->image = stbi_load(location, &this->width,
		&this->height, &this->channels, 0);

	if (!image) {
		cout << "Photo is not loaded." << endl;
		cout << "Failed: " << stbi_failure_reason() << endl;
		return;
	}

	if (channels != 3 && channels != 4) {
		cout << "Unsupported image format." << endl;
		return;
	}

	auto end = chrono::high_resolution_clock::now();

	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tImage loading time: " << duration.count() << "ms" << endl;

	convert_to_grayscale_parallel();
}

Photo::Photo(const char* new_location, string new_type) : location(new_location), type(new_type), line_counter(0) {
	if (!filesystem::exists(this->location))
	{
		cout << "FILE DOES NOT EXIST." << endl;
		return;
	}

	auto start = chrono::high_resolution_clock::now();

	this->image = stbi_load(location, &this->width,
		&this->height, &this->channels, 0);

	if (!image) {
		cout << "Photo is not loaded." << endl;
		cout << "Failed: " << stbi_failure_reason() << endl;
		return;
	}

	if (channels != 3 && channels != 4) {
		cout << "Unsupported image format." << endl;
		return;
	}

	auto end = chrono::high_resolution_clock::now();

	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tImage loading time: " << duration.count() << "ms" << endl;

	convert_to_grayscale_serial();
}

void Photo::convert_to_grayscale_parallel() {
	auto start = chrono::high_resolution_clock::now();

	set_gray_image(new unsigned char[this->width * this->height]);

	parallel_for(blocked_range<size_t>(0, this->height),
		[&](const blocked_range<size_t>& range) {
			for (size_t y = range.begin(); y != range.end(); y++) {
				for (size_t x{ 0 }; x < this->width; x++) {
					int index = (y * this->width + x) * channels;

					unsigned char red = image[index];
					unsigned char green = image[index + 1];
					unsigned char blue = image[index + 2];

					gray_image[y * this->width + x] =
						static_cast<unsigned char>(
							0.299 * red + 0.587 * green + 0.114 * blue);
				}
			}
		});

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tConverting to grayscale time: " <<
		duration.count() << "ms" << endl;

	detect_edges_parallel();
}

void Photo::convert_to_grayscale_serial() {
	auto start = chrono::high_resolution_clock::now();

	set_gray_image(new unsigned char[this->width * this->height]);

	for (size_t y{ 0 }; y < this->height; y++) {
		for (size_t x{ 0 }; x < this->width; x++) {
			int index = (y * this->width + x) * channels;

			unsigned char red = image[index];
			unsigned char green = image[index + 1];
			unsigned char blue = image[index + 2];

			gray_image[y * this->width + x] =
				static_cast<unsigned char>(
					0.299 * red + 0.587 * green + 0.114 * blue);
		}
	}

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tConverting to grayscale time: " <<
		duration.count() << "ms" << endl;

	detect_edges_serial();
}

void Photo::detect_edges_parallel() {
	auto start = chrono::high_resolution_clock::now();

	set_edges(new unsigned char[this->width * this->height]);
	memset(this->edges, 0, this->width * this->height);
	
	parallel_for(blocked_range<size_t>(1, this->height - 1),
		[&](const blocked_range<size_t>& range) {
			for (size_t y = range.begin(); y != range.end(); y++) {
				for (size_t x{ 1 }; x < this->width - 1; x++) {
					int gx = 
						-this->gray_image[(y - 1) * this->width + (x - 1)]
						+ this->gray_image[(y - 1) * this->width + (x + 1)]
						- 2 * this->gray_image[y * this->width + (x - 1)]
						+ 2 * this->gray_image[y * this->width + (x + 1)]
						- this->gray_image[(y + 1) * this->width + (x - 1)]
						+ this->gray_image[(y + 1) * this->width + (x + 1)];

					int gy =
						-this->gray_image[(y - 1) * this->width + (x - 1)]
						- 2 * this->gray_image[(y - 1) * this->width + x]
						- this->gray_image[(y - 1) * this->width + (x + 1)]
						+ this->gray_image[(y + 1) * this->width + (x - 1)]
						+ 2 * this->gray_image[(y + 1) * this->width + x]
						+ this->gray_image[(y + 1) * this->width + (x + 1)];

					int magnitude = static_cast<int>(sqrt(gx * gx + gy * gy));

					this->edges[y * this->width + x] = (magnitude > THRESHOLD) ? EDGE : NOT_EDGE;
				}
			}
		});

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tEdge detection time: " <<
		duration.count() << "ms" << endl;

	hough_transformation_parallel();
}

void Photo::detect_edges_serial() {
	auto start = chrono::high_resolution_clock::now();

	set_edges(new unsigned char[this->width * this->height]);
	memset(this->edges, 0, this->width * this->height);

	for (size_t y{ 1 }; y < this->height - 1; y++) {
		for (size_t x{ 1 }; x < this->width - 1; x++) {
			int gx =
				-this->gray_image[(y - 1) * this->width + (x - 1)]
				+ this->gray_image[(y - 1) * this->width + (x + 1)]
				- 2 * this->gray_image[y * this->width + (x - 1)]
				+ 2 * this->gray_image[y * this->width + (x + 1)]
				- this->gray_image[(y + 1) * this->width + (x - 1)]
				+ this->gray_image[(y + 1) * this->width + (x + 1)];

			int gy =
				-this->gray_image[(y - 1) * this->width + (x - 1)]
				- 2 * this->gray_image[(y - 1) * this->width + x]
				- this->gray_image[(y - 1) * this->width + (x + 1)]
				+ this->gray_image[(y + 1) * this->width + (x - 1)]
				+ 2 * this->gray_image[(y + 1) * this->width + x]
				+ this->gray_image[(y + 1) * this->width + (x + 1)];

			int magnitude = static_cast<int>(sqrt(gx * gx + gy * gy));

			this->edges[y * this->width + x] = (magnitude > THRESHOLD) ? EDGE : NOT_EDGE;
		}
	}

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tEdge detection time: " <<
		duration.count() << "ms" << endl;

	hough_transformation_serial();
}

void Photo::hough_transformation_parallel() {
	auto start = chrono::high_resolution_clock::now();

	int max_rho = static_cast<int>
		(sqrt(this->width * this->width + this->height * this->height));
	int rho_size = 2 * max_rho + 1;

	this->accumulator = vector<vector<int>>(THETA_SIZE, vector<int>(rho_size, 0));

	parallel_for(blocked_range<size_t>(0, this->height),
		[&](const blocked_range<size_t>& range) {
			for (size_t y = range.begin(); y != range.end(); y++) {
				for (size_t x{ 0 }; x < this->width; x++) {
					if (this->edges[y * this->width + x] != EDGE)
						continue;

					for (size_t theta{ 0 }; theta < THETA_SIZE; theta++) {
						double radius = theta * PI / THETA_SIZE;

						int rho_idx = static_cast<int>
							((x * cos(radius) + y * sin(radius)) + max_rho);

						if (rho_idx < 0 || rho_idx >= rho_size) continue;

						this->accumulator[theta][rho_idx]++;
					}
				}
			}
		});

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tHough transformation time: " <<
		duration.count() << "ms" << endl;

	detect_lines_parallel();
}

void Photo::hough_transformation_serial() {
	auto start = chrono::high_resolution_clock::now();

	int max_rho = static_cast<int>
		(sqrt(this->width * this->width + this->height * this->height));
	int rho_size = 2 * max_rho + 1;

	this->accumulator = vector<vector<int>>(THETA_SIZE, vector<int>(rho_size, 0));

	for (size_t y{ 0 }; y < this->height; y++) {
		for (size_t x{ 0 }; x < this->width; x++) {
			if (this->edges[y * this->width + x] != EDGE)
				continue;

			for (size_t theta{ 0 }; theta < THETA_SIZE; theta++) {
				double radius = theta * PI / THETA_SIZE;

				int rho_idx = static_cast<int>
					((x * cos(radius) + y * sin(radius)) + max_rho);

				if (rho_idx < 0 || rho_idx >= rho_size) continue;

				this->accumulator[theta][rho_idx]++;
			}
		}
	}

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tHough transformation time: " <<
		duration.count() << "ms" << endl;

	detect_lines_serial();
}

void Photo::detect_lines_parallel() {
	auto start = chrono::high_resolution_clock::now();

	int rho_size = accumulator[0].size();
	int max_rho = static_cast<int>(sqrt(width * width + height * height));

	lines.clear();

	parallel_for(blocked_range<size_t>(1, THETA_SIZE - 1),
		[&](const blocked_range<size_t>& range) {
			for (size_t theta = range.begin(); theta != range.end(); theta++) {
				for (size_t rho = 1; rho < rho_size - 1; rho++) {
					int votes = accumulator[theta][rho];

					if (votes < LINE_THRESHOLD) continue;

					bool is_max = true;

					for (int dt = -1; dt <= 1 && is_max; dt++) {
						for (int dr = -1; dr <= 1; dr++) {
							if (dt == 0 && dr == 0) continue;

							if (accumulator[theta + dt][rho + dr] > votes) {
								is_max = false;
								break;
							}
						}
					}

					if (is_max) {
						lines.push_back({ (int)rho - max_rho, (int)theta, votes });
						this->line_counter++;
					}
				}
			}
		}
	);

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tLine detection time: " <<
		duration.count() << "ms" << endl;
	cout << "\tLines detected: " << this->line_counter << endl;

	draw_lines();
}

void Photo::detect_lines_serial() {
	auto start = chrono::high_resolution_clock::now();

	int rho_size = accumulator[0].size();
	int max_rho = static_cast<int>(sqrt(width * width + height * height));

	lines.clear();

	for (size_t theta{ 1 }; theta < THETA_SIZE - 1; theta++) {
		for (size_t rho = 1; rho < rho_size - 1; rho++) {
			int votes = accumulator[theta][rho];

			if (votes < LINE_THRESHOLD) continue;

			bool is_max = true;

			for (int dt = -1; dt <= 1 && is_max; dt++) {
				for (int dr = -1; dr <= 1; dr++) {
					if (dt == 0 && dr == 0) continue;

					if (accumulator[theta + dt][rho + dr] > votes) {
						is_max = false;
						break;
					}
				}
			}

			if (is_max) {
				lines.push_back({ (int)rho - max_rho, (int)theta, votes });
				this->line_counter++;
			}
		}
	}

	auto end = chrono::high_resolution_clock::now();
	auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);

	cout << "\tLine detection time: " <<
		duration.count() << "ms" << endl;
	cout << "\tLines detected: " << this->line_counter << endl;

	draw_lines();
}

void Photo::draw_lines() {
	for (const auto& line : lines) {
		int rho = get<0>(line);
		int theta = get<1>(line);

		double radius = theta * PI / THETA_SIZE;

		if (fabs(sin(radius)) > 1e-6) {
			int x1 = static_cast<int>((rho - 0 * sin(radius)) / cos(radius));
			int x2 = static_cast<int>((rho - (this->height - 1) * sin(radius)) / cos(radius));

			draw_pixel(x1, 0, x2, this->height - 1);
		}
		else {
			int x = static_cast<int>(rho / cos(radius));

			draw_pixel(x, 0, x, this->height - 1);
		}
	}

	size_t last_slash = static_cast<string>(this->location).find_last_of("/\\");
	string file = static_cast<string>(this->location).substr(last_slash + 1);

	if (this->type == "serial") {
		stbi_write_png((OUTPUT_SERIAL_DIR + file).c_str(),
			this->width, this->height, 3, image, this->width * 3);
		cout << endl << "Saved to: " << OUTPUT_SERIAL_DIR + file << endl;
	}
	else {
		stbi_write_png((OUTPUT_PARALLEL_DIR + file).c_str(),
			this->width, this->height, 3, image, this->width * 3);
		cout << endl << "Saved to: " << OUTPUT_PARALLEL_DIR + file << endl;
	}

	delete[] this->image;
	delete[] this->gray_image;
	delete[] this->edges;
}

void Photo::draw_pixel(int x1, int y1, int x2, int y2) {
	int dx = abs(x2 - x1);
	int dy = abs(y2 - y1);

	int steps = max(dx, dy);

	for (int i{ 0 }; i <= steps; i++) {
		int x = x1 + (x2 - x1) * i / steps;
		int y = y1 + (y2 - y1) * i / steps;

		if (x >= 0 && x < this->width && y >= 0 && y < this->height) {
			int idx = (y * this->width + x) * 3;

			image[idx] = 255;
			image[idx + 1] = 0;
			image[idx + 2] = 0;
		}
	}
}

void Photo::set_gray_image(unsigned char* new_gray_image) {
	this->gray_image = new_gray_image;
}

void Photo::set_edges(unsigned char* new_edges) {
	this->edges = new_edges;
}

string Photo::get_type() {
	return this->type;
}