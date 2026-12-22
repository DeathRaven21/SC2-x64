#include "BuildTemplateSort.h"

namespace Moho {
void SortTemplate(BuildTemplate::Entries& items) {                             // 0xa935b0
    detail::TemplateSorter{}.Sort(items.begin(),items.end(),int(items.size()));
}
} // namespace Moho
