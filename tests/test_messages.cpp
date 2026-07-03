#include "test_common.hpp"
#include "sokomoja/message_thread.hpp"
using namespace sokomoja;
int main() {
    auto threads = threadsFromJsonText("{\"id\":\"t1\",\"buyerId\":\"b1\",\"sellerId\":\"s1\",\"messages\":[{\"from\":\"b1\",\"to\":\"s1\",\"body\":\"Is this available?\"}]} ");
    CHECK_EQ(threads.size(), 1u);
    CHECK_TRUE(threads[0].validate().ok());
    auto bad = messageFromJson(parseJson("{\"from\":\"b1\",\"body\":\"\"}"));
    CHECK_TRUE(!bad.validate().ok());
    return 0;
}
