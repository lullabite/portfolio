#include <stdio.h>
#include <math.h>
#include <locale.h>

class TXT_TO_DXF {

private:
	const char* dxf_file_name, * txt_coor_file, * txt_top_file;
	int coords_num, tops_num,
		* top_data;
	double* coor_data;
	FILE* txt_coor, * txt_top, * dxf;

	void mark_value(int marker, int value) { fprintf(dxf, "%3d\n%d\n", marker, value); }
	void mark_value(int marker, double value) { fprintf(dxf, "%3d\n%lf\n", marker, value); }
	void mark_value(int marker, const char* value) { fprintf(dxf, "%3d\n%s\n", marker, value); }

	void coor(int num_coor, double x, double y) {
		printf("> Set coordinates (%lf; %lf)...\n", x, y);
		mark_value(num_coor + 10, x);
		mark_value(num_coor + 20, y);
	}

	void init_dxf_file() {
		fopen_s(&dxf, dxf_file_name, "w");
		mark_value(0, "SECTION");
		mark_value(2, "ENTITIES");
		printf("> File %s has been created!\n", dxf_file_name);
	}

	void save_close() {
		this->mark_value(0, "ENDSEC");
		this->mark_value(0, "EOF");
		fclose(txt_coor);
		fclose(txt_top);
		fclose(dxf);
	}

	void line(double x1, double y1, double x2, double y2) {
		mark_value(0, "LINE");
		mark_value(8, "0");
		coor(0, x1, y1);
		coor(1, x2, y2);
		printf("> Line (%lf;%lf) - (%lf;%lf) has been created!\n", x1, y1, x2, y2);
	}

	FILE* open_txt(FILE* file, const char* file_name) {
		if (fopen_s(&file, file_name, "r") == NULL) {
			printf("File %s has been opened!\n", file_name);
			return file;
		}
		printf("Err: No such file called %s!\n", file_name);
		return NULL;
	}

	void write_in_pairs(FILE* file, int* pairs, int num_count) {
		int i, x, y;
		for (i = 0; i < num_count * 2; i += 2) {
			fscanf_s(file, "%d %d", &x, &y);
			pairs[i] = x;
			pairs[i + 1] = y;
		}
	}

	void write_in_pairs(FILE* file, double* pairs, int num_count) {
		int i;
		double x, y;
		for (i = 0; i < num_count * 2; i += 2) {
			fscanf_s(file, "%lf %lf", &x, &y);
			pairs[i] = x;
			pairs[i + 1] = y;
		}
	}

public:

	TXT_TO_DXF(const char* dxf_file_name, const char* txt_coor_file, const char* txt_top_file) {
		this->dxf_file_name = dxf_file_name;
		this->txt_coor_file = txt_coor_file;
		this->txt_top_file = txt_top_file;
	}

	int open_files() {
		txt_coor = open_txt(txt_coor, txt_coor_file);
		txt_top = open_txt(txt_top, txt_top_file);
		if ((txt_coor == NULL) || (txt_top == NULL))
			return NULL;
		fscanf_s(txt_coor, "%d", &coords_num);
		fscanf_s(txt_top, "%d", &tops_num);

		coor_data = new double[coords_num * 2];
		top_data = new int[tops_num * 2];
		write_in_pairs(txt_coor, coor_data, coords_num);
		write_in_pairs(txt_top, top_data, tops_num);
	}

	void write_to_dxf() {
		init_dxf_file();
		double x1, y1, x2, y2;
		for (int i = 0; i < tops_num * 2 - 1; i += 2) {
			x1 = coor_data[(top_data[i] - 1) * 2];
			y1 = coor_data[(top_data[i] - 1) * 2 + 1];
			x2 = coor_data[(top_data[i + 1] - 1) * 2];
			y2 = coor_data[(top_data[i + 1] - 1) * 2 + 1];
			line(x1, y1, x2, y2);
		}
		save_close();
	}
};

struct Pair {
	double first = NULL, second = NULL;
	int num = NULL;
	Pair* next = NULL;
};


struct Pairs_data {

	Pair* head = NULL;
	int size = 0;

	int create_node(double first, double second) {
		if (!head) {
			head = new Pair;
			head->first = first;
			head->second = second;
			head->num = 1;
			size++;
			return 1;
		}
		Pair* node = head;
		while (node->next) {
			if ((node->next->first == first) && (node->next->second == second))
				return 0;
			node = node->next;
		}
		node->next = new Pair;
		node->next->first = first;
		node->next->second = second;
		node->next->num = node->num + 1;
		size++;
		return 1;
	}

	int search_coord(double first, double second) {
		Pair* node = head;
		while ((node->first != first) || (node->second != second))
			node = node->next;
		return node->num;
	}
};

class Constructor {
private:
	const char* coor_file_name, * top_file_name;
	FILE* coor_file, * top_file;
	Pairs_data* coor_data = new Pairs_data;
	Pairs_data* top_data = new Pairs_data;
	double
		len = 0,
		height = 0,
		hei = 0,
		h = 0;

	int
		count = 0;

	void add_dataset_to_file() {
		Pair* node = coor_data->head;
		fprintf(coor_file, "%d\n", coor_data->size);
		while (node) {
			fprintf(coor_file, "%lf %lf\n", node->first, node->second);
			node = node->next;
		}

		node = top_data->head;
		fprintf(top_file, "%d\n", top_data->size);
		while (node) {
			fprintf(top_file, "%d %d\n", (int)node->first, (int)node->second);
			node = node->next;
		}
	}

	void open_close_file(const char* file_name, int mode) {
		switch (mode)
		{
		case 0:
		{
			if (file_name == coor_file_name)
				fclose(coor_file);
			else
				fclose(top_file);
			printf("File %s has been closed!\n", file_name);
		} break;
		case 1: {
			if (file_name == coor_file_name)
				fopen_s(&coor_file, coor_file_name, "w");
			else
				fopen_s(&top_file, top_file_name, "w");
			printf("File %s has been opened!\n", file_name);
		} break;
		}
	}

	void line(double x1, double y1, double x2, double y2) {
		coor_data->create_node(x1, y1);
		coor_data->create_node(x2, y2);

		top_data->create_node(
			coor_data->search_coord(x1, y1),
			coor_data->search_coord(x2, y2)
		);
	}
	double f(double x) {
		return h * x * (x - len * count);
	}
	void build() {
		double ert = 0;
		int i;
		line(0, hei, count * len, hei);
		ert = 0;
		double x, y, dx = count * len / 100;
		for (x = 0; x <= count * len + 1e-6; x += dx) {
			y = f(x);
			if (x > 0) {
				line(x - dx, (f(x - dx)), x, y);
			}
		}
		double x1, y1, dx1 = len;
		bool leftToRight = true;
		for (x1 = 0; x1 <= count * len; x1 += dx1) {
			y1 = f(x1);
			if (x1 == count * len) continue; {
				if (y1 < hei) {
					line(ert, y1, ert, hei);
				}
				else {
					line(ert, hei, ert, y1);
				}
				ert += len;
			}

		}
		line(ert, y1, ert, hei);
	}

public:
	Constructor(const char* coor_file_name, const char* top_file_name) {
		this->coor_file_name = coor_file_name;
		this->top_file_name = top_file_name;
		open_close_file(coor_file_name, 1);
		open_close_file(top_file_name, 1);
	}
	void construct(int count, double len, double height, double hei) {
		this->count = count;
		this->len = len;
		this->height = height;
		this->hei = hei;
		this->h = (-4 * height) / ((count * len) * (count * len));
		build();
		add_dataset_to_file();
		open_close_file(coor_file_name, 0);
		open_close_file(top_file_name, 0);
	}
};
int main() {
	setlocale(LC_ALL, "rus");
	const char
		* coor = "coor.txt",
		* top = "top.txt";
	char
		dxf[40];
	double
		len, height, hei;
	int count;
	printf("VVedite kol-vo paneley, ih dliny, max visoty and visoty linii, a zatem nazvanie file:\n");
	setlocale(LC_ALL, "eng");
	scanf_s("%d %lf %lf %lf", &count, &len, &height, &hei);
	gets_s(dxf);
	gets_s(dxf);
	Constructor Bridge(coor, top);
	Bridge.construct(count, len, height, hei);

	TXT_TO_DXF txt(dxf, coor, top);
	txt.open_files();
	txt.write_to_dxf();

	setlocale(LC_ALL, "rus");
}
