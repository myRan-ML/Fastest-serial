#include <iostream>
#include <set>
#include <future>
#include <chrono>
#include <optional>
#include "Base/Metrics.h"
#include "Base/Timer.h"
#include "DataStructure/Graph.h"
#include "SpecialSubgraphs/SmallCycle.h"
#include "SubgraphMatching/DataGraph.h"
#include "SubgraphMatching/PatternGraph.h"
#include "SubgraphMatching/CandidateSpace.h"
#include "SubgraphMatching/CandidateFilter.h"
#include "SubgraphCounting/Option.h"
#include "SubgraphCounting/CardinalityEstimation.h"

/************************** 命名空间 *************************/
using namespace std;
using namespace GraphLib;

/**************************** 全局变量 *************************/
std::set<std::string> scientific_type_results = {"#CandTree"};
std::set<std::string> double_type_results = {
     "Est", "CSBuildTime", "TreeCountTime", "TreeSampleTime", "GraphSampleTime", "QueryTime"
};
std::set<std::string> longlong_type_results = {};
std::vector<std::string> print_order = {
    "#CSVertex", "#CSEdge", "#CandTree", "#TreeTrials", "#TreeSuccess", "Est",
    "CSBuildTime", "TreeCountTime", "TreeSampleTime", "GraphSampleTime", "QueryTime"
};

std::vector<dict> results;
std::string query_path;
Timer timer;
std::vector<PatternGraph*> pattern_graphs;
std::deque<std::string> query_names;
double total_time = 0.0;

struct ProcessResult {
    dict query_result;
    double est;
};

void read_ans(const std::string& dataset) {
    std::string ans_file_name = query_path;
    cout << "Reading from: " << ans_file_name << endl;
    ifstream ans_in(ans_file_name);
    if (!ans_in) {
        cout << "Error: Unable to open file " << ans_file_name << endl;
        return;
    }
    while (!ans_in.eof()) {
        string name;
        ans_in >> name;
        if (name.empty()) continue;
        name = "../dataset/" + dataset + "/query_graph/" + name;
        query_names.push_back(name);
    }
}

void read_filter_option(const string& opt, const string &filter, CardinalityEstimation::CardEstOption& option) {
    if (opt.substr(2) == "STRUCTURE") {
        if (filter == "X") option.structure_filter = SubgraphMatching::NO_STRUCTURE_FILTER;
        else if (filter == "3") option.structure_filter = SubgraphMatching::TRIANGLE_SAFETY;
        else if (filter == "4") option.structure_filter = SubgraphMatching::FOURCYCLE_SAFETY;
    }
}

int32_t main(int argc, char *argv[]) {
    string dataset = "wordnet";
    CardinalityEstimation::CardEstOption opt;

    char do_query = 'T';
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            switch (argv[i][1]) {
                case 'd': dataset = argv[i + 1]; break;
                case 'q': query_path = argv[i + 1]; break;
                case 'K': opt.ub_initial = atoi(argv[i + 1]); break;
                case '-': read_filter_option(string(argv[i]), string(argv[i+1]), opt); break;
                case 'x': do_query = 'F'; break;
            }
        }
    }

    if (query_path.empty()) {
        query_path = "../dataset/"+dataset+"/"+dataset+"_ans.txt";
    }

    string data_path = "../dataset/"+dataset+"/"+dataset+".graph";
    read_ans(dataset);
    DataGraph D; //数据图

    std::cout << "[Perf] Begin Indexing ..." << std::endl;
    D.LoadLabeledGraph(data_path);
    D.Preprocess();
    if (opt.structure_filter >= SubgraphMatching::FOURCYCLE_SAFETY) D.EnumerateLocalFourCycles();
    if (opt.structure_filter >= SubgraphMatching::TRIANGLE_SAFETY) D.EnumerateLocalTriangles();
    opt.MAX_QUERY_VERTEX = 12;
    opt.MAX_QUERY_EDGE = 4;
    std::cout << "[Perf] End Indexing ..." << std::endl; 
    if (do_query == 'F') return 0;



    for (size_t i = 0; i < query_names.size(); i++) {
        // 创建并初始化 PatternGraph
        auto P = std::make_unique<PatternGraph>(); // 使用智能指针
        string query_name = query_names[i];
        
        // 加载和处理查询图
        P->LoadLabeledGraph(query_name);
        P->ProcessPattern(D);
        P->EnumerateLocalTriangles();
        P->EnumerateLocalFourCycles();
        
        // 更新全局最大参数
        opt.MAX_QUERY_VERTEX = std::max(opt.MAX_QUERY_VERTEX, P->GetNumVertices());
        opt.MAX_QUERY_EDGE = std::max(opt.MAX_QUERY_EDGE, P->GetNumEdges());
        
        // 立即处理当前 PatternGraph
        cout << "Start Processing " << query_name << endl;
        try {
            CardinalityEstimation::FaSTestCardinalityEstimation local_estimator(&D, opt);
            double est = local_estimator.EstimateEmbeddings(P.get()); // 获取原始指针
    
            dict query_result = local_estimator.GetResult();
            query_result["Est"] = est;
            
            // [保持原有的打印逻辑...]
            for (auto &key : print_order) {
                if (query_result.find(key) == query_result.end()) continue;
                    any value = query_result[key];
                if (double_type_results.count(key)) {
                    printf("  [Result] %-20s: %.04lf\n", key.c_str(), any_cast<double>(value));
                } else if (scientific_type_results.count(key)) {
                    printf("  [Result] %-20s: %.04g\n", key.c_str(), any_cast<double>(value));
                } else if (longlong_type_results.count(key)) {
                    printf("  [Result] %-20s: %lld\n", key.c_str(), any_cast<long long>(value));
                } else {
                    printf("  [Result] %-20s: %d\n", key.c_str(), any_cast<int>(value));
                }
            }
            results.push_back(query_result);
            cout << query_name << " Finished!\n";
        } catch (...) {
            cerr << "Error processing " << query_name << ". Skipping." << endl;
            continue;
        }
    }
    
    timer.Stop();
    cout << fixed << setprecision(2) << "Total Time: " << Total(results, "QueryTime") << "ms\n";

    return 0;
}