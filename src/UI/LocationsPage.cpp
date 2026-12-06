#include "PCH.h"

#include "SKSEMenuFramework.h"
#include "Search/RuntimeIndex.h"
#include "UI/Menu.h"
#include "UI/MenuModel.h"

#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <memory>

namespace whereabouts::ui
{
    namespace
    {
        enum class LocationColumn : std::uint32_t
        {
            Name = 1,
            Plugin = 2,
            Worldspace = 3
        };

        std::string LocalizedLocationCopyConfirmation(
            const LocationCopySelection& selection) noexcept
        {
            if (selection.value.empty()) {
                return TranslateOwned("No ID is available for this location.");
            }
            const auto requested = TranslateOwned(LocationCopyLabel(selection.requested));
            const auto copied = TranslateOwned(LocationCopyLabel(selection.copied));
            return selection.usedFallback ?
                TranslateFormat("No {} - copied {} {}.", requested, copied, selection.value) :
                TranslateFormat("Copied {} {}.", copied, selection.value);
        }
    }

    void Menu::SetupLocationResultColumns(std::uint32_t columns)
    {
        using namespace ImGuiMCP;
        const auto visibility = [columns](int column) {
            return ResultColumnShown(columns, column) ? 0 : ImGuiTableColumnFlags_DefaultHide;
        };
        TableSetupColumn(TranslateText("Location"),
            ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_NoHide,
            0.46F, static_cast<std::uint32_t>(LocationColumn::Name));
        TableSetupColumn(TranslateText("Plugin"), visibility(1), 0.30F,
            static_cast<std::uint32_t>(LocationColumn::Plugin));
        TableSetupColumn(TranslateText("Worldspace"), visibility(2), 0.24F,
            static_cast<std::uint32_t>(LocationColumn::Worldspace));
        TableSetupColumn(TranslateText("FormID"), visibility(3) |
            ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 110.0F);
        TableSetupColumn(TranslateText("EditorID"), visibility(4) |
            ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoSort, 0.24F);
    }

    void Menu::RenderLocationRows(std::span<const LocationSnapshot> locations)
    {
        if (locations.empty()) return;

        const bool showSecondary = ShowsSecondaryResultMetadata(
            settings_.DensityFor(UiDensityArea::Results));
        const float rowHeight = ImGuiMCP::GetTextLineHeightWithSpacing() *
            (showSecondary ? 2.0F : 1.0F);
        const std::unique_ptr<ImGuiMCP::ImGuiListClipper,
            decltype(&ImGuiMCP::ImGuiListClipperManager::Destroy)> clipper{
            ImGuiMCP::ImGuiListClipperManager::Create(),
            ImGuiMCP::ImGuiListClipperManager::Destroy};
        if (!clipper) return;

        // Measure the first row so the clipper includes the table's cell padding.
        const auto rowCount = (std::min)(
            locations.size(), static_cast<std::size_t>((std::numeric_limits<int>::max)()));
        const auto showRowTooltip = [this](
            const std::string& fullText, const std::string& label, float width) {
            if (fullText != label) DelayedTooltip(fullText.c_str());
            else OverflowTooltip(label, width);
        };
        ImGuiMCP::ImGuiListClipperManager::Begin(clipper.get(), static_cast<int>(rowCount), -1.0F);
        while (ImGuiMCP::ImGuiListClipperManager::Step(clipper.get())) {
            for (int index = clipper->DisplayStart; index < clipper->DisplayEnd; ++index) {
                const auto& location = locations[static_cast<std::size_t>(index)];
                ImGuiMCP::PushID(static_cast<int>(location.runtimeFormID));
                ImGuiMCP::TableNextRow(0, rowHeight);
                RowInteraction interaction;
                if (ImGuiMCP::TableSetColumnIndex(0)) {
                    const auto nameHit = BeginRowInteractionCell("##locationName", rowHeight);
                    interaction.Include(nameHit.hovered, nameHit.activated);
                    const auto nameWidth = ImGuiMCP::GetContentRegionAvail().x;
                    const auto nameLabel = SingleLineResultText(location.displayName);
                    ImGuiMCP::TextUnformatted(nameLabel.c_str());
                    const std::string editorID = location.editorID.empty() ? "-" : location.editorID;
                    if (showSecondary) {
                        showRowTooltip(location.displayName, nameLabel, nameWidth);
                        const auto editorWidth = ImGuiMCP::GetContentRegionAvail().x;
                        const auto editorLabel = SingleLineResultText(editorID);
                        ImGuiMCP::TextColored(
                            *ImGuiMCP::GetStyleColorVec4(ImGuiMCP::ImGuiCol_TextDisabled),
                            "%s", editorLabel.c_str());
                        showRowTooltip(editorID, editorLabel, editorWidth);
                    } else {
                        const auto tooltip = std::format(
                            "{}\n{}", location.displayName, editorID);
                        DelayedTooltip(tooltip.c_str());
                    }
                }
                if (ImGuiMCP::TableSetColumnIndex(1)) {
                    const auto pluginHit = BeginRowInteractionCell("##locationPlugin", rowHeight);
                    interaction.Include(pluginHit.hovered, pluginHit.activated);
                    const std::string plugin{location.SourcePlugin()};
                    const auto pluginWidth = ImGuiMCP::GetContentRegionAvail().x;
                    const auto pluginLabel = SingleLineResultText(plugin);
                    ImGuiMCP::TextUnformatted(pluginLabel.c_str());
                    const auto formID = std::format("{:08X}", location.runtimeFormID);
                    if (showSecondary) {
                        showRowTooltip(plugin, pluginLabel, pluginWidth);
                        const auto formIDWidth = ImGuiMCP::GetContentRegionAvail().x;
                        ImGuiMCP::TextColored(
                            *ImGuiMCP::GetStyleColorVec4(ImGuiMCP::ImGuiCol_TextDisabled),
                            "%s", formID.c_str());
                        OverflowTooltip(formID, formIDWidth);
                    } else {
                        const auto tooltip = std::format("{}\n{}", plugin, formID);
                        DelayedTooltip(tooltip.c_str());
                    }
                }
                if (ImGuiMCP::TableSetColumnIndex(2)) {
                    const auto worldHit = BeginRowInteractionCell("##locationWorld", rowHeight);
                    interaction.Include(worldHit.hovered, worldHit.activated);
                    const std::string worldspace = location.worldspace.empty() ?
                        TranslateOwned("Interior") : location.worldspace;
                    const auto worldspaceWidth = ImGuiMCP::GetContentRegionAvail().x;
                    const auto worldspaceLabel = SingleLineResultText(worldspace);
                    ImGuiMCP::TextUnformatted(worldspaceLabel.c_str());
                    if (showSecondary) {
                        showRowTooltip(worldspace, worldspaceLabel, worldspaceWidth);
                        if (!location.containingLocation.empty()) {
                            const auto containingWidth = ImGuiMCP::GetContentRegionAvail().x;
                            const auto containingLabel = SingleLineResultText(location.containingLocation);
                            ImGuiMCP::TextColored(
                                *ImGuiMCP::GetStyleColorVec4(ImGuiMCP::ImGuiCol_TextDisabled),
                                "%s", containingLabel.c_str());
                            showRowTooltip(location.containingLocation, containingLabel, containingWidth);
                        }
                    } else {
                        const auto tooltip = location.containingLocation.empty() ? worldspace :
                            std::format("{}\n{}", worldspace, location.containingLocation);
                        DelayedTooltip(tooltip.c_str());
                    }
                }
                if (ImGuiMCP::TableSetColumnIndex(3)) {
                    const auto hit = BeginRowInteractionCell("##locationFormId", rowHeight);
                    interaction.Include(hit.hovered, hit.activated);
                    ImGuiMCP::Text("%08X", location.runtimeFormID);
                }
                if (ImGuiMCP::TableSetColumnIndex(4)) {
                    const auto hit = BeginRowInteractionCell("##locationEditorId", rowHeight);
                    interaction.Include(hit.hovered, hit.activated);
                    const auto width = ImGuiMCP::GetContentRegionAvail().x;
                    const auto label = SingleLineResultText(location.editorID);
                    ImGuiMCP::TextUnformatted(label.empty() ? "-" : label.c_str());
                    showRowTooltip(location.editorID, label, width);
                }
                const bool selected = selectedLocation_ &&
                    selectedLocation_->runtimeFormID == location.runtimeFormID;
                ApplyUnifiedRowBackground(interaction, selected);
                if (interaction.activated) SelectLocation(location);
                ImGuiMCP::PopID();
            }
        }
        ImGuiMCP::ImGuiListClipperManager::End(clipper.get());
    }

    void Menu::RenderLocations()
    {
        RefreshForIndexGeneration();
        if (RenderUninstallLockedPage()) return;
        if (const auto refresh = locationSearchRefreshState_.Consume()) {
            RunLocationSearch(*refresh);
        }

        ImGuiMCP::SeparatorText(TranslateText("Search locations"));
        ImGuiMCP::Spacing();
        const bool wideControls = UseWideLocationControls(ImGuiMCP::GetContentRegionAvail().x);
        ImGuiMCP::SetNextItemWidth(SearchInputWidthWithKeyboard(
            wideControls ? 420.0F : ImGuiMCP::GetContentRegionAvail().x));
        const auto label = std::format(
            "{}##WhereaboutsLocationSearch", TranslateText("Location name or ID"));
        const bool submitted = ImGuiMCP::InputText(
            label.c_str(),
            locationSearchText_.data(),
            locationSearchText_.size(),
            ImGuiMCP::ImGuiInputTextFlags_EnterReturnsTrue);
        const bool edited = ImGuiMCP::IsItemEdited();
        DelayedTooltip(TranslateText(
            "Search by cell name, EditorID, FormID, plugin, location, or worldspace."));
        const bool applied = RenderSearchKeyboard("##WhereaboutsLocationSearch", locationSearchText_, true, true);
        if (submitted || applied) RunLocationSearch(SearchRun::Submitted);
        else if (edited && settings_.liveSearch) RunLocationSearch(SearchRun::Preview);
        if (wideControls) ImGuiMCP::SameLine();
        if (ImGuiMCP::Button(TranslateText("Search"))) {
            RunLocationSearch(SearchRun::Submitted);
        }

        const std::array sortNames{
            TranslateText("Name"), TranslateText("Plugin"), TranslateText("Worldspace")};
        if (wideControls) ImGuiMCP::SameLine();
        ImGuiMCP::SetNextItemWidth(155.0F);
        if (ImGuiMCP::BeginCombo(
                TranslateText("Sort by"),
                sortNames[std::clamp(locationSortIndex_, 0, 2)])) {
            for (int index = 0; index < static_cast<int>(sortNames.size()); ++index) {
                if (ImGuiMCP::Selectable(sortNames[index], locationSortIndex_ == index)) {
                    locationSortIndex_ = index;
                    locationSortUiDirty_ = true;
                    RunLocationSearch(locationSearchRefreshState_.Current());
                }
            }
            ImGuiMCP::EndCombo();
        }
        if (wideControls) ImGuiMCP::SameLine();
        if (ImGuiMCP::Checkbox(TranslateText("Ascending"), &locationAscending_)) {
            locationSortUiDirty_ = true;
            RunLocationSearch(locationSearchRefreshState_.Current());
        }

        if (!locationSearchError_.empty()) {
            const auto message = TranslateFormat("Search error: {}", locationSearchError_);
            ImGuiMCP::TextWrapped("%s", message.c_str());
        }
        ImGuiMCP::Spacing();
        const auto available = ImGuiMCP::GetContentRegionAvail();
        const auto layout = ChoosePaneLayout(available.x);
        constexpr float spacing = 8.0F;
        const float resultWidth = layout == PaneLayout::SideBySide ?
            (available.x - spacing) * std::clamp(locationPaneRatio_, 0.3F, 0.7F) : available.x;
        const float resultHeight = layout == PaneLayout::Stacked ?
            ComputeStackedPaneHeight(available.y, locationPaneRatio_) : 0.0F;

        if (ImGuiMCP::BeginChild(
                "##WhereaboutsLocationResults",
                {resultWidth, resultHeight},
                ImGuiMCP::ImGuiChildFlags_Border)) {
            const auto summary = TranslateFormat(
                "{} shown / {} matches", locationResults_.size(), locationResultTotal_);
            ImGuiMCP::TextUnformatted(summary.c_str());
            ImGuiMCP::Separator();
            const auto footer = SelectResultFooter(
                locationSearchRefreshState_.Current(),
                locationResults_.size(),
                locationResultTotal_);
            const float resultRowsHeight = footer == ResultFooter::None ? 0.0F :
                -ImGuiMCP::GetFrameHeightWithSpacing() * 1.35F;
            if (ImGuiMCP::BeginChild("##WhereaboutsLocationRows", {0.0F, resultRowsHeight})) {
                const auto pushedColors = PushThemeSafeRowColors();
                const auto density = settings_.DensityFor(UiDensityArea::Results);
                constexpr auto table = ResultTable::Locations;
                const auto tableID = ResultTableID(table, density);
                if (ImGuiMCP::BeginTable(
                        tableID.c_str(), 5,
                        ImGuiMCP::ImGuiTableFlags_RowBg |
                            ImGuiMCP::ImGuiTableFlags_BordersInnerH |
                            ImGuiMCP::ImGuiTableFlags_SizingStretchProp |
                            ImGuiMCP::ImGuiTableFlags_Hideable |
                            ImGuiMCP::ImGuiTableFlags_NoSavedSettings |
                            ImGuiMCP::ImGuiTableFlags_Resizable |
                            ImGuiMCP::ImGuiTableFlags_Reorderable |
                            ImGuiMCP::ImGuiTableFlags_Sortable |
                            ImGuiMCP::ImGuiTableFlags_SortTristate)) {
                    const auto columns = settings_.TableColumns(table, density, kLocationTableColumns);
                    SetupLocationResultColumns(columns);
                    ImGuiMCP::TableHeadersRow();
                    const auto visibleColumns = SaveResultColumns(table, density, columns, 0b11111U);
                    if (locationTableDensity_ != density || visibleColumns != columns) {
                        locationTableDensity_ = density;
                        locationSortUiDirty_ = true;
                    }
                    if (locationSortUiDirty_) {
                        for (int index = 0; index < 3; ++index) {
                            if (ResultColumnShown(visibleColumns, index)) {
                                ImGuiMCP::TableSetColumnSortDirection(
                                    index, ImGuiMCP::ImGuiSortDirection_None, false);
                            }
                        }
                        if (ResultColumnShown(visibleColumns, locationSortIndex_)) {
                            ImGuiMCP::TableSetColumnSortDirection(
                                locationSortIndex_,
                                locationAscending_ ? ImGuiMCP::ImGuiSortDirection_Ascending :
                                                     ImGuiMCP::ImGuiSortDirection_Descending,
                                false);
                        }
                        locationSortUiDirty_ = false;
                        if (auto* specs = ImGuiMCP::TableGetSortSpecs()) specs->SpecsDirty = false;
                    } else if (auto* specs = ImGuiMCP::TableGetSortSpecs(); specs && specs->SpecsDirty) {
                        if (specs->SpecsCount > 0) {
                            const auto& spec = specs->Specs[0];
                            const int sortIndex = spec.ColumnUserID ==
                                static_cast<std::uint32_t>(LocationColumn::Plugin) ? 1 :
                                spec.ColumnUserID ==
                                static_cast<std::uint32_t>(LocationColumn::Worldspace) ? 2 : 0;
                            const bool ascending = spec.SortDirection !=
                                ImGuiMCP::ImGuiSortDirection_Descending;
                            if (locationSortIndex_ != sortIndex || locationAscending_ != ascending) {
                                locationSortIndex_ = sortIndex;
                                locationAscending_ = ascending;
                                RunLocationSearch(locationSearchRefreshState_.Current());
                            }
                        } else if (ResultColumnShown(visibleColumns, locationSortIndex_)) {
                            locationSortIndex_ = 0;
                            locationAscending_ = true;
                            ImGuiMCP::TableSetColumnSortDirection(
                                0, ImGuiMCP::ImGuiSortDirection_Ascending, false);
                            RunLocationSearch(locationSearchRefreshState_.Current());
                        }
                        specs->SpecsDirty = false;
                    }
                    RenderLocationRows(locationResults_);
                    ImGuiMCP::EndTable();
                }
                ImGuiMCP::Dummy({0.0F, ImGuiMCP::GetTextLineHeightWithSpacing()});
                if (pushedColors > 0) ImGuiMCP::PopStyleColor(pushedColors);
            }
            ImGuiMCP::EndChild();

            if (footer == ResultFooter::ExpandPreview) {
                const auto labelMore = TranslateFormat(
                    "Show {} more - click",
                    RemainingResultCount(locationResults_.size(), locationResultTotal_));
                if (ImGuiMCP::Button(labelMore.c_str(), {-1.0F, 0.0F})) {
                    RunLocationSearch(SearchRun::Submitted);
                }
            } else if (footer == ResultFooter::RefineSearch) {
                const auto refine = TranslateFormat(
                    "{} shown / refine your search to see the remaining {}",
                    locationResults_.size(),
                    RemainingResultCount(locationResults_.size(), locationResultTotal_));
                ImGuiMCP::TextUnformatted(refine.c_str());
            }
        }
        ImGuiMCP::EndChild();

        if (layout == PaneLayout::SideBySide) ImGuiMCP::SameLine(0.0F, spacing);
        if (ImGuiMCP::BeginChild(
                "##WhereaboutsLocationDetails",
                {0.0F, 0.0F},
                ImGuiMCP::ImGuiChildFlags_Border)) {
            if (selectedLocation_) RenderLocationDetails();
            else ImGuiMCP::TextUnformatted(TranslateText("No location selected."));
        }
        ImGuiMCP::EndChild();
        RenderRootModals();
    }

    void Menu::RenderLocationDetails()
    {
        ImGuiMCP::SeparatorText(TranslateText("Selected Location"));
        if (!selectedLocation_) {
            ImGuiMCP::TextUnformatted(TranslateText("No location selected."));
            return;
        }

        const auto& location = *selectedLocation_;
        ImGuiMCP::Spacing();
        ImGuiMCP::TextUnformatted(location.displayName.c_str());
        ImGuiMCP::Spacing();
        if (ImGuiMCP::BeginTable(
                "##WhereaboutsLocationDetailTable",
                2,
                ImGuiMCP::ImGuiTableFlags_SizingStretchProp |
                    ImGuiMCP::ImGuiTableFlags_RowBg)) {
            ImGuiMCP::TableSetupColumn(
                "##WhereaboutsLocationDetailLabel",
                ImGuiMCP::ImGuiTableColumnFlags_WidthFixed,
                175.0F);
            ImGuiMCP::TableSetupColumn(
                "##WhereaboutsLocationDetailValue",
                ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
            const auto detail = [](const char* label, const std::string& value) {
                ImGuiMCP::TableNextRow();
                static_cast<void>(ImGuiMCP::TableSetColumnIndex(0));
                ImGuiMCP::TextUnformatted(TranslateText(label));
                static_cast<void>(ImGuiMCP::TableSetColumnIndex(1));
                ImGuiMCP::TextWrapped("%s", value.empty() ? "-" : value.c_str());
            };
            detail("Cell", location.displayName);
            detail("EditorID", location.editorID);
            detail("Plugin", std::string{location.SourcePlugin()});
            detail("FormID", std::format("{:08X}", location.runtimeFormID));
            detail("Location record", location.containingLocation);
            detail("Worldspace", location.worldspace);
            detail("Type", TranslateOwned(location.interior ? "Interior" : "Exterior"));
            if (location.hasExteriorGrid) {
                detail("Exterior grid", std::format(
                    "{}, {}", location.exteriorCellX, location.exteriorCellY));
            }
            ImGuiMCP::EndTable();
        }
        ImGuiMCP::Spacing();
        ImGuiMCP::SetNextItemWidth(-1.0F);
        if (ImGuiMCP::BeginCombo("##WhereaboutsLocationCopy", TranslateText("Copy"))) {
            constexpr std::array copyKinds{
                LocationCopyKind::FormID,
                LocationCopyKind::EditorID,
                LocationCopyKind::Stable,
                LocationCopyKind::CocCommand};
            for (const auto kind : copyKinds) {
                const auto label = TranslateOwned(LocationCopyLabel(kind));
                if (ImGuiMCP::Selectable(label.c_str())) {
                    const auto selection = ResolveLocationCopy(location, kind);
                    if (!selection.value.empty()) {
                        ImGuiMCP::SetClipboardText(selection.value.c_str());
                    }
                    SetLocationStatus(LocalizedLocationCopyConfirmation(selection));
                }
            }
            ImGuiMCP::EndCombo();
        }
        DelayedTooltip(TranslateText("Choose which location value to copy."));
        if (ImGuiMCP::Button(TranslateText("Travel to Location"), {-1.0F, 0.0F})) {
            RequestLocationTravel();
        }
        DelayedTooltip(TranslateText("Closes the menu, then asks Skyrim to load this cell."));
        const auto status = LocationStatus();
        if (!status.empty()) {
            ImGuiMCP::Spacing();
            ImGuiMCP::TextWrapped("%s", status.c_str());
        }
    }
}
