#include "TemplateLogic.h"

namespace ipt::template_module {

std::string BuildGreeting(std::string_view greeting, std::string_view documentName,
                          int runCount, bool showCount) {
    std::string line(greeting.empty() ? std::string_view("Hello") : greeting);
    line += ", ";
    line += documentName.empty() ? std::string_view("no document") : documentName;
    if (showCount && runCount > 0) {
        line += " (run ";
        line += std::to_string(runCount);
        line += ")";
    }
    return line;
}

} // namespace ipt::template_module
