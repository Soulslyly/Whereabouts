#include "PCH.h"

#include "Core/SpatialPresentation.h"

#include "SKSEMenuFramework.h"
#include "Search/RuntimeIndex.h"
#include "Tracking/TrackingService.h"
#include "UI/Menu.h"

#include <format>

namespace whereabouts::ui
{
    void Menu::RenderTracked()
    {
        RefreshForIndexGeneration();
        if (RenderUninstallLockedPage()) return;
        if (ImGuiMCP::BeginChild(
                "##WhereaboutsTrackedPageScroll",
                {0.0F, 0.0F},
                ImGuiMCP::ImGuiChildFlags_None)) {
        [&] {
        ImGuiMCP::SeparatorText(TranslateText("Tracked NPCs"));
        ImGuiMCP::Spacing();
        SyncSelectedTarget();

        const auto snapshots = index_.Snapshot();
        std::vector<NpcSnapshot> tracked;
        if (snapshots) for (const auto& npc : *snapshots->catalog) {
            if (npc.tracked) tracked.push_back(npc);
        }
        const auto deathEntries = savedNpcs_.TrackedDeaths();
        const auto favoriteEntries = savedNpcs_.Favorites();
        std::vector<TrackedDeathEntry> missingBodies;
        for (const auto& entry : deathEntries) {
            if (entry.state == TrackedDeathState::BodyMissing) missingBodies.push_back(entry);
        }

        const bool trackingBusy = tracking_.Busy();
        const auto toolbarWidth = ImGuiMCP::GetContentRegionAvail().x;
        const auto* toolbarStyle = ImGuiMCP::GetStyle();
        const auto clearWidth = ImGuiMCP::CalcTextSize(TranslateText("Clear All Markers")).x +
            (toolbarStyle ? toolbarStyle->FramePadding.x * 2.0F : 8.0F);
        ImGuiMCP::BeginDisabled(tracked.empty() || trackingBusy);
        if (ImGuiMCP::Button(TranslateText("Clear All Markers"))) {
            ImGuiMCP::OpenPopup(TranslateText("Clear all tracking markers?"));
        }
        ImGuiMCP::EndDisabled();
        if (trackingBusy) {
            DelayedTooltip(
                TranslateText("Tracking is updating."),
                ImGuiMCP::ImGuiHoveredFlags_AllowWhenDisabled);
        }
        RenderSavedListSearch(
            trackedListSearch_, trackedListPagination_, "##TrackedListSearch",
            true, toolbarWidth, clearWidth);

        CenterNextModal();
        if (ImGuiMCP::BeginPopupModal(
                TranslateText("Clear all tracking markers?"),
                nullptr,
                ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGuiMCP::TextUnformatted(TranslateText(
                "Remove all active Whereabouts map markers?"));
            if (ImGuiMCP::Button(TranslateText("Clear"))) {
                const auto token = operationEpoch_.Capture();
                if (!token || !SubmitGameTask(*token, [this](OperationEpochToken token) {
                        const auto result = tracking_.ClearAll(token);
                        if (!result) logger::warn("Clear tracking failed: {}", result.error());
                        SetCommandStatus(result ? TranslateOwned("Tracking clear queued.") : result.error());
                    })) SetCommandStatus("The current game session is not ready.");
                ImGuiMCP::CloseCurrentPopup();
            }
            ImGuiMCP::SameLine();
            if (ImGuiMCP::Button(TranslateText("Cancel"))) ImGuiMCP::CloseCurrentPopup();
            ImGuiMCP::EndPopup();
        }

        std::vector<SavedListSearchDocument> trackedDocuments;
        trackedDocuments.reserve(tracked.size());
        for (const auto& npc : tracked) trackedDocuments.push_back(SavedListDocument(npc));
        std::vector<SavedListSearchDocument> missingDocuments;
        missingDocuments.reserve(missingBodies.size());
        for (const auto& entry : missingBodies) missingDocuments.push_back(SavedListDocument(entry));
        const auto trackedRows = FilterSavedListRows(trackedDocuments, trackedListSearch_.data());
        const auto missingRows = FilterSavedListRows(missingDocuments, trackedListSearch_.data());
        const auto filteredCount = trackedRows.size() + missingRows.size();
        const auto density = settings_.DensityFor(UiDensityArea::SavedLists);
        const bool showSecondary = ShowsSecondaryResultMetadata(density);
        const float measuredLineHeight = ImGuiMCP::GetTextLineHeightWithSpacing();
        const float rowHeight = measuredLineHeight * (showSecondary ? 2.0F : 1.0F);
        const auto pageCapacity = SavedListPageCapacity(
            density, measuredLineHeight * 10.0F, rowHeight);
        NormalizeListPagination(
            trackedListPagination_, filteredCount, pageCapacity, density);
        const auto page = VisibleSavedListPage(filteredCount, pageCapacity, trackedListPagination_);
        const auto pageEnd = page.first + page.count;

        ImGuiMCP::Spacing();
        if (tracked.empty() && missingBodies.empty()) {
            ImGuiMCP::TextUnformatted(TranslateText("No tracked NPCs."));
        } else {
            const auto capacity = TranslateFormat(
                "Active markers: {} / 100 | Missing bodies: {}",
                tracked.size(),
                missingBodies.size());
            ImGuiMCP::TextUnformatted(capacity.c_str());
            if (filteredCount == 0) {
                ImGuiMCP::TextUnformatted(TranslateText("No matching entries."));
            } else {
            const auto pushedColors = PushThemeSafeRowColors();
            constexpr auto table = ResultTable::Tracked;
            const auto tableID = ResultTableID(table, density);
            if (ImGuiMCP::BeginTable(
                    tableID.c_str(), 5,
                    ImGuiMCP::ImGuiTableFlags_RowBg |
                        ImGuiMCP::ImGuiTableFlags_BordersInnerH |
                        ImGuiMCP::ImGuiTableFlags_SizingStretchProp |
                        ImGuiMCP::ImGuiTableFlags_Hideable |
                        ImGuiMCP::ImGuiTableFlags_NoSavedSettings |
                        ImGuiMCP::ImGuiTableFlags_Resizable |
                        ImGuiMCP::ImGuiTableFlags_Reorderable)) {
                const auto columns = settings_.TableColumns(table, density,
                    IsSuperCompactResultDensity(density) ? kNpcTableSuperCompactColumns : kNpcTableDetailedColumns);
                SetupNpcResultColumns(columns, settings_.rowButtonAction == kDisabledActionID ? 60.0F :
                    density == ResultDensity::Detailed ? 112.0F : 56.0F, true, false);
                ImGuiMCP::TableHeadersRow();
                static_cast<void>(SaveResultColumns(table, density, columns, 0b11111U));

                const auto renderName = [&](std::string_view label, std::string_view plugin, std::uint32_t formID) {
                    const auto name = SingleLineResultText(std::string(label));
                    const auto width = ImGuiMCP::GetContentRegionAvail().x;
                    ImGuiMCP::TextUnformatted(name.c_str());
                    const auto identity = std::format("{} / {:08X}", plugin.empty() ? "Dynamic" : plugin, formID);
                    if (showSecondary) {
                        OverflowTooltip(name, width);
                        const auto identityWidth = ImGuiMCP::GetContentRegionAvail().x;
                        ImGuiMCP::TextColored(*ImGuiMCP::GetStyleColorVec4(ImGuiMCP::ImGuiCol_TextDisabled),
                            "%s", identity.c_str());
                        OverflowTooltip(identity, identityWidth);
                    } else {
                        const auto tooltip = std::format("{}\n{}", label, identity);
                        DelayedTooltip(tooltip.c_str());
                    }
                };
                for (std::size_t filteredIndex = page.first;
                     filteredIndex < (std::min)(pageEnd, trackedRows.size()); ++filteredIndex) {
                    const auto& npc = tracked[trackedRows[filteredIndex]];
                    ImGuiMCP::PushID(static_cast<int>(npc.ReferenceRuntimeID()));
                    ImGuiMCP::TableNextRow(0, rowHeight);
                    RowInteraction interaction;
                    const bool selected = selected_ &&
                        selected_->ReferenceRuntimeID() == npc.ReferenceRuntimeID();
                    if (BeginNpcResultCell(interaction, NpcTableColumn::Name, "##trackedNpcCell", rowHeight)) {
                        renderName(npc.displayName, npc.SourcePlugin(), npc.ReferenceRuntimeID());
                    }
                    if (BeginNpcResultCell(interaction, NpcTableColumn::Status, "##trackedStatusCell", rowHeight)) {
                        const bool favorite = npc.StableReference().IsPersistable() &&
                            std::ranges::any_of(favoriteEntries, [&](const auto& entry) {
                                return entry.identity == npc.StableReference();
                            });
                        RenderDenseStatusBadges(npc, false, selected, favorite);
                    }
                    if (BeginNpcResultCell(interaction, NpcTableColumn::Location, "##trackedLocationCell", rowHeight)) {
                        RenderNpcLocationCell(npc, showSecondary);
                    }
                    if (BeginNpcResultCell(interaction, NpcTableColumn::FormID, "##trackedFormIdCell", rowHeight)) {
                        ImGuiMCP::Text("%08X", npc.ReferenceRuntimeID());
                    }
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::Action))) {
                        RenderQuickActionButton(npc, TargetSource::Tracked);
                    }
                    ApplyUnifiedRowBackground(interaction, selected);
                    HandleNpcRowActivation(interaction, npc, TargetSource::Tracked);
                    ImGuiMCP::PopID();
                }

                const auto firstMissing = page.first > trackedRows.size() ? page.first - trackedRows.size() : 0;
                const auto lastMissing = pageEnd > trackedRows.size() ?
                    (std::min)(missingRows.size(), pageEnd - trackedRows.size()) : 0;
                for (std::size_t filteredIndex = firstMissing; filteredIndex < lastMissing; ++filteredIndex) {
                    const auto& entry = missingBodies[missingRows[filteredIndex]];
                    const auto entryKey = entry.identity ? StableIdentitySearchText(*entry.identity) :
                        std::format("{:08X}", entry.runtimeFormID);
                    ImGuiMCP::PushID(entryKey.c_str());
                    ImGuiMCP::TableNextRow(0, rowHeight);
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::Name))) {
                        renderName(entry.lastKnownName.empty() ? "Unknown NPC" : entry.lastKnownName,
                            entry.identity ? std::string_view(entry.identity->plugin) : std::string_view{},
                            entry.runtimeFormID);
                    }
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::Status))) {
                        RenderDenseStatusBadges({}, true);
                    }
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::Location))) {
                        const auto location = SingleLineResultText(entry.lastKnownLocation.empty() ?
                            "Last location unknown" : entry.lastKnownLocation);
                        const auto width = ImGuiMCP::GetContentRegionAvail().x;
                        ImGuiMCP::TextUnformatted(location.c_str());
                        OverflowTooltip(location, width);
                    }
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::FormID))) {
                        ImGuiMCP::Text("%08X", entry.runtimeFormID);
                    }
                    if (ImGuiMCP::TableSetColumnIndex(static_cast<int>(NpcTableColumn::Action))) {
                        if (ImGuiMCP::Button(settings_.symbolListControls ? "X##RemoveRecord" : TranslateText("Remove Record"))) {
                            static_cast<void>(savedNpcs_.RemoveTrackedDeath(entry));
                            ImGuiMCP::PopID();
                            ImGuiMCP::EndTable();
                            if (pushedColors > 0) ImGuiMCP::PopStyleColor(pushedColors);
                            return;
                        }
                        DelayedTooltip(TranslateText("Removes this missing-body history entry."));
                    }
                    ImGuiMCP::PopID();
                }
                ImGuiMCP::EndTable();
            }
            if (pushedColors > 0) ImGuiMCP::PopStyleColor(pushedColors);
            RenderSavedListPagination(
                "##TrackedPagination", filteredCount, pageCapacity, trackedListPagination_);
            }
            if (!missingBodies.empty()) {
                ImGuiMCP::TextWrapped("%s", TranslateText(
                    "M means the body is no longer available. Remove Record dismisses that history entry."));
            }
        }
        ImGuiMCP::TextWrapped("%s", TranslateText(
            "Up to 100 active markers. Missing-body records use no marker slots."));
        if (selected_) {
            ImGuiMCP::Spacing();
            RenderDetails(settings_.DensityFor(UiDensityArea::SelectedNpc));
        }
        }();
        }
        ImGuiMCP::EndChild();
        RenderRootModals();
    }
}
