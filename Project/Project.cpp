#include "Photo.h"

#include <iostream>
#include <filesystem>
#include <vector>
#include <chrono>

string INPUT_DIR = "./resources/input/";

void list_photos();
chrono::milliseconds generate_photos_parallel(vector<string>);
chrono::milliseconds generate_photos_serial(vector<string>);

int main() {
	list_photos();
}

void list_photos() {
	vector<string> pictures;

	filesystem::path path = INPUT_DIR;

	for (const auto& picture : filesystem::directory_iterator(path))
		pictures.push_back(picture.path().filename().string());

	auto duration_parallel = generate_photos_parallel(pictures);
	auto duration_serial = generate_photos_serial(pictures);

	cout << "===== RESULTS =====" << endl;
	cout << "\tParallel duration: " << duration_parallel.count() << "ms" << endl;
	cout << "\tSerial duration: " << duration_serial.count() << "ms" << endl;
	cout << "\tParallel speed up: " 
		 << fixed << setprecision(2)
		 << double(duration_serial.count()) / duration_parallel.count() << endl;
}

chrono::milliseconds generate_photos_parallel(vector<string> pictures) {
	cout << "===== PARALLEL DRAWING =====" << endl;
	cout << "----------------------------" << endl << endl;
	
	auto start = chrono::high_resolution_clock::now();
	for (const string& picture : pictures) {
		cout << "===== " << picture << " =====" << endl;

		Photo photo((INPUT_DIR + picture).c_str());
		
		cout << "=============================" << endl << endl;
	}
	auto end = chrono::high_resolution_clock::now();

	return chrono::duration_cast<chrono::milliseconds>(end - start);
}

chrono::milliseconds generate_photos_serial(vector<string> pictures) {
	cout << "====== SERIAL DRAWING ======" << endl;
	cout << "----------------------------" << endl << endl;

	auto start = chrono::high_resolution_clock::now();
	for (const string& picture : pictures) {
		cout << "===== " << picture << " =====" << endl;

		Photo photo((INPUT_DIR + picture).c_str(), "serial");

		cout << "=============================" << endl << endl;
	}
	auto end = chrono::high_resolution_clock::now();

	return chrono::duration_cast<chrono::milliseconds>(end - start);
}
