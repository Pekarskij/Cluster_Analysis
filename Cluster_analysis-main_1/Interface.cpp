#include "Interface.h"
#include <cctype>
#include <type_traits>
#include <stdexcept>

namespace {
void uppercase(string& word) {
    for (char& ch : word) ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
}

bool more(istringstream& stream) {
    stream >> ws;
    return !stream.eof();
}

template<class T>
void read_value(istringstream& stream, T& value) {
    if (!(stream >> value) || (!stream.eof() && !isspace(stream.peek())))
        throw invalid_argument("Missing or invalid parameter. See HELP");
    if constexpr (is_floating_point_v<T>) {
        if (!isfinite(value)) throw invalid_argument("Expected a finite number");
    }
}

template<class... Args>
void parameters(istringstream& stream, Args&... args) {
    (read_value(stream, args), ...);
    if (more(stream)) throw invalid_argument("Unexpected parameter. See HELP");
}

void check(int status) {
    if (status == -1) throw invalid_argument("Create a nonempty field with GC first");
    if (status == -2) throw invalid_argument("This command is unavailable in the current field state. "
                                             "Edit before MATRIX and analyze after MATRIX");
    if (status) throw runtime_error("Command failed");
}
}

Interface::Interface(bool enabled, Controller* c)
    : write_log(enabled), cc(c), log_file_name("log.txt") {
    if (enabled) {
        logger.open(log_file_name);
        if (!logger) {
            cerr << "Cannot open " << log_file_name << endl;
            write_log = false;
            cc->set_logging(false);
        }
    }
}

int Interface::run() {
    cout << "Type HELP to see the list of supported commands." << endl;
    string command;
    while (getline(cin, command) && manager(command) != -1) {}
    return 0;
}

void Interface::log(const string& s) {
    if (write_log) logger << s << endl;
}

void Interface::show(const string& s) {
    cout << s << endl;
    log("< " + s);
}

int Interface::run(ifstream& inp) {
    if (!inp.is_open()) {
        show("File not found");
        return -1;
    }
    string command;
    while (getline(inp, command) && manager(command) != -1) {}
    return 0;
}

int Interface::manager(const string& line) {
    istringstream args(line);
    string command;
    if (!(args >> command) || command.front() == '#') return 0;
    log("> " + line);
    cout << line << endl;
    uppercase(command);
    try {
        if (command == "EXIT") {
            parameters(args);
            show("Finishing...");
            return -1;
        } else if (command == "HELP") {
            parameters(args);
            string manual;
            cc->get_help(manual);
            ifstream file(manual);
            if (!file) throw runtime_error("Manual file not found");
            string text;
            while (getline(file, text)) show(text);
        } else if (command == "LOG") {
            if (!more(args)) {
                show(write_log ? "Logs are being written" : "Logs are not being written");
                return 0;
            }
            int flag;
            parameters(args, flag);
            if (flag != 0 && flag != 1) throw invalid_argument("Use LOG 0 or LOG 1");
            if (flag == 0 && !logger.is_open()) {
                logger.open(log_file_name, ios::app);
                if (!logger) throw runtime_error("Cannot open " + log_file_name);
            }
            cc->set_logging(flag == 0);
            write_log = flag == 0;
            show(write_log ? "Writing logs started" : "Writing logs stopped");
        } else if (command == "GC") {
            double x, y, sx, sy;
            int n = 100;
            read_value(args, x);
            read_value(args, y);
            read_value(args, sx);
            read_value(args, sy);
            if (more(args)) parameters(args, n);
            check(cc->add_cloud_in_field(x, y, sx, sy, n));
            show("Cloud created");
        } else if (command == "BUFFER") {
            string operation;
            read_value(args, operation);
            uppercase(operation);
            if (operation == "ADD") {
                if (more(args)) {
                    int id;
                    parameters(args, id);
                    check(cc->add_cloud_from_field_in_buffer(id));
                } else check(cc->add_all_clouds_from_field_in_buffer());
                show("Added to buffer");
            } else if (operation == "UNLOAD") {
                parameters(args);
                check(cc->upload_all_clouds_from_buffer_in_field());
                show("Buffer unloaded to the field");
            } else if (operation == "SHIFT") {
                double x, y;
                parameters(args, x, y);
                check(cc->shift_all_clouds_in_buffer(Point(x, y)));
                show("Buffer shifted");
            } else if (operation == "ROTATE" || operation == "ZOOM") {
                double value;
                parameters(args, value);
                if (operation == "ROTATE") check(cc->turn_all_clouds_in_bufffer(value));
                else check(cc->compression_all_clouds_in_buffer(value));
                show(operation == "ROTATE" ? "Buffer rotated" : "Buffer zoomed");
            } else throw invalid_argument("Unknown buffer operation");
        } else if (command == "MATRIX") {
            parameters(args);
            check(cc->matrix());
            show("Field is readonly now. You can analyze it.");
        } else if (command == "PRINTF") {
            parameters(args);
            check(cc->print_field());
            show("Field printed");
        } else if (command == "HISTOGRAM") {
            int bins;
            parameters(args, bins);
            check(cc->creat_field_histogram(bins));
            show("Histogram saved");
        } else if (command == "INFOFINDCLUSTER" || command == "INFOFC") {
            parameters(args);
            vector<Find_cluster> results;
            check(cc->get_find_clusters(results));
            for (size_t i = 0; i < results.size(); ++i) {
                auto& result = results[i];
                string name = result.get_alg();
                string msg = to_string(i) + ": alg - " + name;
                if (name == "Binary" || name == "Wave" || name == "forel" || name == "DBSCAN")
                    msg += "; d = " + to_string(result.get_delta());
                if (result.get_k()) msg += "; k = " + to_string(result.get_k());
                if (result.get_p()) msg += "; p = " + to_string(result.get_p());
                if (result.get_t()) msg += "; t = " + to_string(result.get_t());
                show(msg + "; clusters: " + to_string(result.get_number_clusters_in_find_cluster()));
            }
        } else if (command == "STREE") {
            parameters(args);
            check(cc->tree());
            show("Spanning tree completed");
        } else if (command == "DELAUNAY") {
            parameters(args);
            check(cc->tri_delaunay());
            show("Triangulation completed");
        } else if (command == "INTER") {
            double x, y, value = 0;
            parameters(args, x, y);
            int status = cc->function_interpolation(Point(x, y), value);
            if (status != -3) check(status);
            auto score = cc->interpolation_score();
            string message = status == -3 ? "Low interpolation quality " : "Interpolation completed ";
            show(message + to_string(value) + ", R^2 = " + (score ? to_string(*score) : "undefined"));
        } else if (command == "BINARY" || command == "WAVE" || command == "FOREL") {
            double d;
            parameters(args, d);
            if (command == "BINARY") check(cc->binary(d));
            else if (command == "WAVE") check(cc->wave(d));
            else check(cc->forel(d));
            show(command == "BINARY" ? "Incidence matrix is created" : "Field is clustered");
        } else if (command == "DBSCAN") {
            double delta;
            int k;
            parameters(args, delta, k);
            check(cc->dbscan(delta, k));
            show("Field is clustered");
        } else if (command == "KMEANS" || command == "EM") {
            int k;
            parameters(args, k);
            check(command == "EM" ? cc->em_(k) : cc->k_m(k));
            show("Field is clustered");
        } else if (command == "KMCORES" || command == "HA") {
            int k, option;
            parameters(args, k, option);
            check(command == "KMCORES" ? cc->kmcore(k, option) : cc->hierarchy(k, option));
            show("Field is clustered");
        } else throw invalid_argument("Unknown command. See HELP");
    } catch (const exception& error) {
        show(string("Error: ") + error.what());
    }
    return 0;
}
