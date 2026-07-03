#include "test_common.hpp"
#include "sokomoja/json_store.hpp"
#include <filesystem>
using namespace sokomoja;
int main() {
    auto tmp = std::filesystem::temp_directory_path() / "sokomoja_json_store_test";
    JsonStore store(tmp);
    JsonValue::object_type obj; obj["name"] = JsonValue("Baringo maize"); obj["price"] = JsonValue(300.0);
    store.write("sample.json", JsonValue(obj));
    auto read = store.read("sample.json");
    CHECK_EQ(read["name"].asString(), "Baringo maize");
    std::string err;
    CHECK_TRUE(!tryParseJson("{broken", &err).has_value());
    CHECK_TRUE(!err.empty());
    return 0;
}
