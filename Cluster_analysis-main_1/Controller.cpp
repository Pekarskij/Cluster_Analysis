#include "Controller.h"

Controller::Controller(bool enabled) : analysis_state(false), log_file_name("log_ctrl.txt"), write_log(false) {
    if (enabled) {
        logger.open(log_file_name);
        write_log = logger.is_open();
        if (!write_log) cerr << "Cannot open " << log_file_name << endl;
    }
}

void Controller::set_logging(bool enabled) {
    if (enabled && !logger.is_open()) {
        logger.open(log_file_name, ios::app);
        if (!logger) throw runtime_error("Cannot open " + log_file_name);
    }
    write_log = enabled;
}

void Controller::log(const string& s) {
    if (write_log) logger << s << endl;
}

int Controller::get_help(string& file_name) {
    log("> help");
    file_name = "help.txt";
    return 0;
}

bool Controller::get_analysis_state() { return analysis_state; }

int Controller::check_state(bool analyze) {
    if (!field) {
        log("< Field does not exist");
        return -1;
    }
    if (analysis_state != analyze) {
        log(analyze ? "< Run MATRIX first" : "< Field is read-only");
        return -2;
    }
    return 0;
}

int Controller::add_cloud_in_field(double x, double y, double sx, double sy, int n) {
    log("> gc " + to_string(x) + " " + to_string(y) + " " + to_string(sx) + " " + to_string(sy) + " " + to_string(n));
    if (analysis_state) return -2;
    if (n <= 0) throw invalid_argument("GC requires a positive point count");
    Cloud cloud(x, y, sx, sy, n);
    if (!field) field = make_unique<Field>();
    field->add_cloud_in_field(cloud);
    log("< Cloud created");
    return 0;
}

int Controller::print_field() {
    log("> print_field");
    if (int err = check_state(true)) return err;
    field->print_field();
    return 0;
}

int Controller::get_find_clusters(vector<Find_cluster>& fc) {
    if (int err = check_state(true)) return err;
    fc = find_clusters;
    return 0;
}

int Controller::add_cloud_from_field_in_buffer(int id) {
    log("> buffer add " + to_string(id));
    if (int err = check_state(false)) return err;
    if (id < 0 || id >= field->get_number_clouds_in_field()) throw out_of_range("Unknown cloud id");
    field->add_cloud_from_field_in_buffer(id);
    return 0;
}

int Controller::add_all_clouds_from_field_in_buffer() {
    log("> buffer add");
    if (int err = check_state(false)) return err;
    field->add_all_clouds_from_field_in_buffer();
    return 0;
}

int Controller::upload_all_clouds_from_buffer_in_field() {
    log("> buffer unload");
    if (int err = check_state(false)) return err;
    field->upload_all_clouds_from_buffer_in_field();
    return 0;
}

int Controller::shift_all_clouds_in_buffer(Point v) {
    log("> buffer shift");
    if (int err = check_state(false)) return err;
    field->shift_all_clouds_in_buffer(v);
    return 0;
}

int Controller::turn_all_clouds_in_bufffer(double phi) {
    log("> buffer rotate");
    if (int err = check_state(false)) return err;
    field->turn_all_clouds_in_bufffer(phi);
    return 0;
}

int Controller::compression_all_clouds_in_buffer(double lambda) {
    log("> buffer zoom");
    if (int err = check_state(false)) return err;
    field->compression_all_clouds_in_buffer(lambda);
    return 0;
}

int Controller::creat_field_histogram(int bins) {
    log("> histogram " + to_string(bins));
    if (int err = check_state(true)) return err;
    field->creat_field_histogram(bins);
    return 0;
}

int Controller::matrix() {
    log("> Matrix");
    if (!field || !field->get_number_points_in_field()) return -1;
    field->create_dist_mat();
    analysis_state = true;
    log("< Field is readonly now.");
    return 0;
}

// A failed export must not add a partial entry or shift future result indices.
void Controller::record(Find_cluster result, const string& name, double delta, int k,
                        int p, int t, vector<int>* types, vector<vector<Point>>* cores) {
    int index = 0;
    for (auto& previous : find_clusters) if (previous.get_alg() == name) ++index;
    result.assign_alg(name);
    result.assign_alg_number(index);
    result.assign_delta(delta);
    result.assign_k(k);
    result.assign_p(p);
    result.assign_t(t);

    if (name == "Binary") result.print_binary_algorithm(field.get());
    else if (name == "Wave") result.print_wave_algorithm(field.get());
    else if (name == "forel") result.print_forel_algorithm(field.get());
    else if (name == "DBSCAN") result.print_dbscan_algorithm(field.get(), *types);
    else if (name == "k means") result.print_k_means_algorithm(field.get());
    else if (name == "kmcores") result.print_kmcores_algorithm(field.get(), *cores);
    else if (name == "EM") result.print_em_algorithm(field.get());
    else if (name == "ha") result.print_ha_algorithm(field.get());
    find_clusters.push_back(result);
    log("< " + name + " completed");
}

int Controller::binary(double delta) {
    log("> binary " + to_string(delta));
    if (int err = check_state(true)) return err;
    if (!(delta > 0)) throw invalid_argument("BINARY requires delta > 0");
    Find_cluster result;
    result.create_binary(field.get(), delta);
    record(result, "Binary", delta);
    return 0;
}

int Controller::wave(double delta) {
    log("> wave " + to_string(delta));
    if (int err = check_state(true)) return err;
    if (delta < 0) throw invalid_argument("WAVE requires delta >= 0");
    w.assign_delta(delta);
    record(w.find_clusters(field.get()), "Wave", delta);
    return 0;
}

int Controller::forel(double radius) {
    log("> forel " + to_string(radius));
    if (int err = check_state(true)) return err;
    f.assign_R(radius);
    record(f.find_clusters(field.get()), "forel", radius);
    return 0;
}

int Controller::dbscan(double delta, int k) {
    log("> dbscan " + to_string(delta) + " " + to_string(k));
    if (int err = check_state(true)) return err;
    vector<int> types;
    db.assign_delta(delta);
    db.assign_k(k);
    record(db.find_clusters(field.get(), types), "DBSCAN", delta, k, 0, 0, &types);
    return 0;
}

int Controller::k_m(int k) {
    log("> kmeans " + to_string(k));
    if (int err = check_state(true)) return err;
    km.assing_k(k);
    record(km.find_clusters(field.get()), "k means", 0, k);
    return 0;
}

int Controller::kmcore(int k, int p) {
    log("> kmcores " + to_string(k) + " " + to_string(p));
    if (int err = check_state(true)) return err;
    vector<vector<Point>> cores;
    kmc.assing_k(k);
    kmc.assing_p(p);
    record(kmc.find_clusters(field.get(), cores), "kmcores", 0, k, p, 0, nullptr, &cores);
    return 0;
}

int Controller::em_(int k) {
    log("> em " + to_string(k));
    if (int err = check_state(true)) return err;
    em.assign_k(k);
    record(em.find_clusters(field.get()), "EM", 0, k);
    return 0;
}

int Controller::tree() {
    log("> spanning tree");
    if (int err = check_state(true)) return err;
    auto edges = T.creat_spanning_tree(field.get());
    T.print_spanning_tree(field.get(), edges);
    return wave(T.get_delta());
}

int Controller::hierarchy(int k, int t) {
    log("> ha " + to_string(k) + " " + to_string(t));
    if (int err = check_state(true)) return err;
    h.assing_k(k);
    h.assing_t(t);
    record(h.hierarchy(field.get()), "ha", 0, k, 0, t);
    return 0;
}

int Controller::tri_delaunay() {
    log("> Delaunay");
    if (int err = check_state(true)) return err;
    if (field->get_number_points_in_field() < 3) throw invalid_argument("DELAUNAY needs at least three points");
    auto points = field->get_points_from_field();
    tri.delaunay_(points);
    tri.delaunay_fprintf(points);
    log("< Field is triangulated");
    return 0;
}

optional<double> Controller::interpolation_score() const {
    if (!Prediction.has_R()) return nullopt;
    return Prediction.get_R();
}

int Controller::function_interpolation(Point p, double& value) {
    log("> Interpolation " + to_string(p.GetX()) + " " + to_string(p.GetY()));
    if (int err = check_state(true)) return err;
    if (Prediction.interpolation(p, field.get()) == -2)
        throw invalid_argument("Point is too far from the clusters");
    Prediction.find_R(field.get());
    value = Prediction.get_f();
    auto score = interpolation_score();
    log("< f = " + to_string(value) + " R = " + (score ? to_string(*score) : "undefined"));
    return score && *score < 0.9 ? -3 : 0;
}
