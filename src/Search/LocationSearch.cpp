#include "Search/LocationSearch.h"

#include "Core/TextFold.h"
#include "Search/SearchText.h"

#include <algorithm>

namespace whereabouts
{
    namespace
    {
        constexpr int kNoMatch = 100;

        int TextRank(std::string_view value, std::string_view query) noexcept
        {
            if (query.empty()) return 0;
            if (value == query) return 0;
            if (value.starts_with(query)) return 1;
            auto position = value.find(query);
            if (position == std::string_view::npos) return kNoMatch;
            for (; position != std::string_view::npos; position = value.find(query, position + 1)) {
                if (value[position - 1] == ' ') return 2;
            }
            return 3;
        }

        int NumericIdRank(const LocationSnapshot& row, std::uint32_t formID) noexcept
        {
            if (formID == row.runtimeFormID) return 0;
            return formID <= 0x00FFFFFF && formID == row.identity.localID ? 1 : kNoMatch;
        }

        int TextMatchRank(const LocationSnapshot& row, std::string_view folded) noexcept
        {
            const auto nameRank = TextRank(row.searchName, folded);
            if (nameRank != kNoMatch) return nameRank;
            const auto editorRank = TextRank(row.searchEditorID, folded);
            if (editorRank != kNoMatch) return 10 + editorRank;
            const auto contextRank = (std::min)(
                TextRank(row.searchContext, folded),
                TextRank(row.searchWorldspace, folded));
            if (contextRank != kNoMatch) return 20 + contextRank;
            const auto pluginRank = TextRank(row.searchPlugin, folded);
            return pluginRank == kNoMatch ? kNoMatch : 30 + pluginRank;
        }
    }

    LocationSearchMatches SearchLocations(
        std::span<const LocationSnapshot> source,
        const LocationSearchQuery& query)
    {
        const auto parsed = ParseSearchText(query.text);
        if (!parsed) return {.error = parsed.error().message};
        const auto folded = FoldTextForSearch(parsed->name);
        const auto foldedPlugin = query.plugin ? FoldTextForSearch(*query.plugin) : std::string{};
        const auto foldedContext = query.context && !query.contextExact ?
            FoldTextForSearch(*query.context) : std::string{};

        struct RankedRow
        {
            const LocationSnapshot* row;
            int rank;
        };
        std::vector<RankedRow> matches;
        matches.reserve(source.size());
        bool foundNumericId = false;
        for (const auto& row : source) {
            if (!query.selectedPlugins.empty()) {
                const auto selected = std::ranges::any_of(
                    query.selectedPlugins,
                    [&](const std::string& plugin) {
                        return SearchTextEqualsNoexcept(plugin, row.identity.plugin);
                    });
                if (!selected) continue;
            } else if (!row.searchPlugin.contains(foldedPlugin)) {
                continue;
            }
            if (query.context) {
                if (query.contextExact) {
                    const auto exact =
                        SearchTextEqualsNoexcept(row.displayName, *query.context) ||
                        SearchTextEqualsNoexcept(row.editorID, *query.context) ||
                        SearchTextEqualsNoexcept(row.containingLocation, *query.context) ||
                        SearchTextEqualsNoexcept(row.worldspace, *query.context);
                    if (!exact) continue;
                } else if (!row.searchContext.contains(foldedContext) &&
                           !row.searchWorldspace.contains(foldedContext) &&
                           !row.searchName.contains(foldedContext) &&
                           !row.searchEditorID.contains(foldedContext)) {
                    continue;
                }
            }
            int rank = kNoMatch;
            switch (parsed->kind) {
            case SearchTextKind::NumericFormID:
                rank = NumericIdRank(row, parsed->formID);
                if (!foundNumericId) {
                    if (rank == kNoMatch) {
                        rank = TextMatchRank(row, folded);
                    } else {
                        // An ID match takes priority over name matches within the active filters.
                        matches.clear();
                        foundNumericId = true;
                    }
                }
                break;
            case SearchTextKind::StableIdentity:
                if (parsed->identity && parsed->identity->localID == row.identity.localID &&
                    SearchTextEqualsNoexcept(parsed->identity->plugin, row.identity.plugin)) {
                    rank = 0;
                }
                break;
            case SearchTextKind::Name:
                rank = TextMatchRank(row, folded);
                break;
            }
            if (rank != kNoMatch) matches.push_back({&row, rank});
        }

        const auto key = [&](const LocationSnapshot& row) -> std::string_view {
            switch (query.sort) {
            case LocationSortKey::Plugin: return row.searchPlugin;
            case LocationSortKey::Worldspace: return row.searchWorldspace;
            case LocationSortKey::Name: return row.searchName;
            }
            return row.searchName;
        };
        std::ranges::sort(matches, [&](const RankedRow& left, const RankedRow& right) {
            if (left.rank != right.rank) return left.rank < right.rank;
            const auto leftKey = key(*left.row);
            const auto rightKey = key(*right.row);
            if (leftKey != rightKey) return query.ascending ? leftKey < rightKey : leftKey > rightKey;
            if (left.row->searchName != right.row->searchName) {
                return left.row->searchName < right.row->searchName;
            }
            return left.row->runtimeFormID < right.row->runtimeFormID;
        });

        LocationSearchMatches result;
        result.total = matches.size();
        constexpr std::size_t kMaximumResults = 1000;
        const auto normalizedLimit = std::clamp<std::size_t>(query.limit, 1, kMaximumResults);
        const auto count = query.unlimitedResults ? matches.size() :
            (std::min)(normalizedLimit, matches.size());
        result.visible.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            result.visible.push_back(*matches[index].row);
        }
        return result;
    }
}
