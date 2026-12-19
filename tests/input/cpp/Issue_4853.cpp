module;
#include <foo.h>
export module primary:partition;

import other;
import :another_partition;
export import :exported_partition;
import : spaced_partition;
import <vector>;

export module app.core : part;

int foo() {
    int a;
}

module :private;
