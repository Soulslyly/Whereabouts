#include "PCH.h"

#include "SKSEMenuFramework.h"
#include "UI/Menu.h"

#include <algorithm>
#include <format>
#include <string_view>

namespace whereabouts::ui
{
    bool Menu::RenderVirtualKeyboardKeys(std::span<char> text) const
    {
        ImGuiMCP::TextUnformatted(text.data());
        ImGuiMCP::Separator();
        ImGuiMCP::Spacing();
        bool edited = false;
        const auto applyEdit = [&](ControllerEdit edit, char character = '\0') {
            edited |= ApplyControllerEdit(text, edit, character);
        };
        for (const auto row : KeyboardRows(settings_.controllerKeyboardLayout)) {
            for (std::size_t index = 0; index < row.size(); ++index) {
                const char label[2]{row[index], '\0'};
                if (ImGuiMCP::Button(label, {34.0F, 0.0F})) {
                    applyEdit(ControllerEdit::Character, row[index]);
                }
                if (index + 1 < row.size()) ImGuiMCP::SameLine();
            }
        }

        ImGuiMCP::Spacing();
        if (ImGuiMCP::Button(TranslateText("Backspace"))) {
            applyEdit(ControllerEdit::Backspace);
        }
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button(TranslateText("Clear"))) applyEdit(ControllerEdit::Clear);
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button(TranslateText("Space"))) {
            applyEdit(ControllerEdit::Space);
        }

        ImGuiMCP::Spacing();
        return edited;
    }

    float Menu::SearchInputWidthWithKeyboard(float available)
    {
        const auto* style = ImGuiMCP::GetStyle();
        const float padding = style ? style->FramePadding.x * 2.0F + style->ItemSpacing.x : 16.0F;
        return (std::max)(1.0F, available - ImGuiMCP::CalcTextSize("...").x - padding);
    }

    bool Menu::RenderSearchKeyboard(const char* fieldID, std::span<char> text, bool sameLine, bool submitUnchanged)
    {
        ImGuiMCP::PushID(fieldID);
        if (sameLine) ImGuiMCP::SameLine();
        const auto title = std::format("{}###WhereaboutsKeyboard{}", TranslateText("Whereabouts Virtual Keyboard"), fieldID);
        if (ImGuiMCP::Button(sameLine ? "..." : TranslateText("Virtual Keyboard"))) {
            keyboardDraft_.assign(text.begin(), text.end());
            ImGuiMCP::OpenPopup(title.c_str());
        }
        if (sameLine) DelayedTooltip(TranslateText("Virtual Keyboard"));

        bool changed = false;
        CenterNextModal();
        if (ImGuiMCP::BeginPopupModal(title.c_str(), nullptr, ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
            if (keyboardDraft_.size() != text.size()) {
                ImGuiMCP::CloseCurrentPopup();
            } else {
                static_cast<void>(RenderVirtualKeyboardKeys(keyboardDraft_));
                if (ImGuiMCP::Button(TranslateText("Apply"))) {
                    changed = std::string_view(keyboardDraft_.data()) != std::string_view(text.data());
                    if (changed) std::ranges::copy(keyboardDraft_, text.begin());
                    changed |= submitUnchanged;
                    ImGuiMCP::CloseCurrentPopup();
                }
                ImGuiMCP::SameLine();
                if (ImGuiMCP::Button(TranslateText("Cancel"))) ImGuiMCP::CloseCurrentPopup();
            }
            ImGuiMCP::EndPopup();
        }
        ImGuiMCP::PopID();
        return changed;
    }

    void Menu::RenderControllerKeyboard()
    {
        CenterNextModal();
        if (!ImGuiMCP::BeginPopupModal(
                TranslateText("Whereabouts Virtual Keyboard"),
                nullptr,
                ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
            return;
        }

        if (RenderVirtualKeyboardKeys(searchText_) && settings_.liveSearch) RunSearch(SearchRun::Preview);
        if (ImGuiMCP::Button(TranslateText("Apply"))) {
            RunSearch(SearchRun::Submitted, true);
            ImGuiMCP::CloseCurrentPopup();
        }
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button(TranslateText("Cancel"))) {
            searchText_.fill('\0');
            const auto maximum = searchText_.size() - 1;
            const auto length = controllerBackup_.size() < maximum ? controllerBackup_.size() : maximum;
            std::copy_n(controllerBackup_.data(), length, searchText_.data());
            results_ = controllerResultsBackup_;
            searchLocationResults_ = controllerLocationResultsBackup_;
            searchSuggestions_ = controllerSuggestionsBackup_;
            resultTotal_ = controllerResultTotalBackup_;
            resultTextMatchTotal_ = controllerResultTextMatchTotalBackup_;
            searchLocationResultTotal_ = controllerLocationResultTotalBackup_;
            searchError_ = controllerSearchErrorBackup_;
            searchRefreshState_.Select(controllerSearchRunBackup_);
            ImGuiMCP::CloseCurrentPopup();
        }
        ImGuiMCP::EndPopup();
    }
}
