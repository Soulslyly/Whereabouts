#pragma once

#include "UI/Localization.h"

#include "Core/NpcSnapshot.h"
#include "Core/LocationSnapshot.h"
#include "Core/SnapshotState.h"
#include "Core/TrackingCompletion.h"
#include "Commands/CommandPolicy.h"
#include "Commands/CommandService.h"
#include "Commands/CommandActions.h"
#include "Lifecycle/OperationEpoch.h"
#include "Lifecycle/OperationQueue.h"
#include "Lifecycle/UiCompletionMailbox.h"
#include "Persistence/Serialization.h"
#include "Persistence/FavoriteService.h"
#include "Persistence/Settings.h"
#include "Persistence/RuntimeSettingsState.h"
#include "Targets/TargetSelection.h"
#include "Search/LocationSearch.h"
#include "Search/SearchEngine.h"
#include "Tracking/UninstallState.h"
#include "UI/MenuModel.h"
#include "UI/LocationTravelGate.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <mutex>
#include <vector>

namespace whereabouts
{
    class RuntimeIndex;
    class IndexCoordinator;
    class TargetResolver;
    class TrackingService;

    namespace ui
    {
        class Menu
        {
        public:
            Menu(
                RuntimeIndex& index,
                IndexCoordinator& indexCoordinator,
                OperationEpoch& operationEpoch,
                OperationQueue& operationQueue,
                UiCompletionMailbox& completions,
                TargetResolver& targets,
                TrackingService& tracking,
                CommandPolicy& commandPolicy,
                CommandService& commandService,
                SavedNpcStore& savedNpcs,
                FavoriteService& favorites,
                Settings& settings,
                RuntimeSettingsState& runtimeSettings,
                const SettingsRepository& settingsRepository) noexcept;
            ~Menu();

            void Register();

            void RenderSearch();
            void RenderLocations();
            void RenderTracked();
            void RenderFavorites();
            void RenderRecent();
            void RenderInspector();
            void RenderSettings();
            void RenderControllerKeyboard();
            void OnFrameworkOpen();
            void OnFrameworkClosed();
            void OnFrameworkAfterRender();
            void RequestSessionReset() noexcept;

        private:
            static void __stdcall SearchCallback();
            static void __stdcall LocationsCallback();
            static void __stdcall TrackedCallback();
            static void __stdcall FavoritesCallback();
            static void __stdcall RecentCallback();
            static void __stdcall InspectorCallback();
            static void __stdcall SettingsCallback();

            [[nodiscard]] bool RenderVirtualKeyboardKeys(std::span<char> text) const;
            [[nodiscard]] static float SearchInputWidthWithKeyboard(float available);
            [[nodiscard]] bool RenderSearchKeyboard(const char* fieldID, std::span<char> text, bool sameLine,
                bool submitUnchanged = false);
            void RunSearch(SearchRun run, bool reseedRandom = false);
            void RunLocationSearch(SearchRun run, bool mainSearch = false);
            void RunInspectorSearch();
            [[nodiscard]] SearchFilters BuildSearchFilters() const;
            void RefreshForIndexGeneration();
            void SyncSelectedTarget();
            void RefreshSelectedSnapshot();
            void QueueIndexRefresh();
            void ApplyTrackingCompletion(TrackingCompletion completion);
            void DrainTrackingCompletions();
            void QueueUseConsoleTarget();
            void QueueUseCrosshairTarget();
            void ClearSelection();
            void SelectSnapshot(const NpcSnapshot& snapshot, TargetSource source);
            void SelectLocation(const LocationSnapshot& snapshot);
            void RenderDetails(ResultDensity density);
            [[nodiscard]] std::string NpcLocationLabel(const NpcSnapshot& npc) const;
            void RenderLocationDetails();
            void RenderSearchLocationResults();
            void RenderLocationRows(std::span<const LocationSnapshot> locations);
            [[nodiscard]] std::string ResultTableID(ResultTable table, ResultDensity density) const;
            void SetupNpcResultColumns(std::uint32_t columns, float actionWidth, bool useAction, bool sortable);
            void SetupLocationResultColumns(std::uint32_t columns);
            void RenderNpcLocationCell(const NpcSnapshot& npc, bool showSecondary);
            static bool BeginNpcResultCell(RowInteraction& interaction, NpcTableColumn column,
                const char* id, float height);
            [[nodiscard]] std::uint32_t SaveResultColumns(
                ResultTable table, ResultDensity density, std::uint32_t previous, std::uint32_t available);
            void RenderSearchFilters(bool& searchOptionsChanged, bool& catalogModeChanged);
            void RenderRootModals();
            void RenderCommandConfirmation();
            void RenderTrackingWarning();
            void RenderPrepareForUninstall();
            void RenderLocationTravelConfirmation();
            void RenderContextualMovementConfirmation();
            [[nodiscard]] bool RenderUninstallLockedPage();
            void RenderUninstallLockedSettings();
            void ResumeAfterUninstallPreparation();
            void RequestLocationTravel();
            void ObserveLocationTravelClose(bool frameworkWindowOpen);
            void SubmitPendingLocationTravel();
            void RequestContextualMovement(ContextualMovementAction action);
            void ObserveContextualMovementClose(bool frameworkWindowOpen);
            void SubmitPendingContextualMovement();
            void SetLocationStatus(std::string status);
            [[nodiscard]] std::string LocationStatus() const;
            static void CenterNextModal();
            static void DelayedTooltip(const char* text, int flags = 0);
            static void OverflowTooltip(
                const std::string& text,
                float availableWidth,
                int flags = 0);
            static RowInteraction BeginRowInteractionCell(const char* id, float height);
            static void ApplyUnifiedRowBackground(
                const RowInteraction& interaction,
                bool selected);
            static int PushThemeSafeRowColors();
            static void RenderDenseStatusBadges(
                const NpcSnapshot& npc,
                bool missing = false,
                bool selected = false,
                bool favorite = false);
            void RequestCommand(CommandKind command);
            void RequestCustomCommand(std::size_t slot);
            void ExecuteCustomCommand(std::size_t slot, std::string expandedCommand);
            void DispatchConfiguredAction(
                const NpcSnapshot& npc,
                TargetSource source,
                std::string_view actionID);
            void HandleNpcRowActivation(
                const RowInteraction& interaction,
                const NpcSnapshot& npc,
                TargetSource source);
            void RenderQuickActionButton(
                const NpcSnapshot& npc,
                TargetSource source,
                float width = -1.0F);
            void RequestPrepareForUninstall();
            void ExecuteCommand(CommandKind command, CommandOptions options = {});
            void QueueEnabledStateRefresh(
                OperationEpochToken token,
                std::uint32_t runtimeFormID,
                bool expectedEnabled,
                std::uint64_t requestSerial,
                std::size_t attemptsRemaining);
            [[nodiscard]] bool SubmitGameTask(
                OperationEpochToken token,
                std::function<void(OperationEpochToken)> task);
            void RollbackOptimisticEnabledState(
                const NpcSnapshot& snapshot,
                bool expectedEnabled);
            void SetCommandStatus(std::string status);
            void CloseCommandSurfaces(CommandKind command);
            [[nodiscard]] std::string CommandStatus() const;
            void RenderSavedEntries(
                const std::vector<SavedNpcEntry>& entries,
                TargetSource source,
                std::string_view query,
                ListPaginationState& pagination);
            bool RenderSavedListSearch(
                std::array<char, 128>& query,
                ListPaginationState& pagination,
                const char* id,
                bool actionRendered,
                float toolbarWidth,
                float actionWidth);
            void RenderSavedListPagination(
                const char* id,
                std::size_t filteredCount,
                std::size_t pageCapacity,
                ListPaginationState& pagination);
            void SaveSettings();
            void ResetAdvancedFilters();
            void ResetFiltersToDefaults();
            [[nodiscard]] std::optional<NpcSnapshot> FindSnapshot(const FormIdentity& identity) const;
            [[nodiscard]] std::optional<bool> PendingExpectedEnabled(
                std::uint32_t runtimeFormID) const;
            void ClearPendingEnabled(
                std::uint32_t runtimeFormID,
                bool expectedEnabled);

            RuntimeIndex& index_;
            IndexCoordinator& indexCoordinator_;
            OperationEpoch& operationEpoch_;
            OperationQueue& operationQueue_;
            UiCompletionMailbox& completions_;
            TargetResolver& targets_;
            TrackingService& tracking_;
            CommandPolicy& commandPolicy_;
            CommandService& commandService_;
            SavedNpcStore& savedNpcs_;
            FavoriteService& favorites_;
            Settings& settings_;
            RuntimeSettingsState& runtimeSettings_;
            const SettingsRepository& settingsRepository_;

            std::array<char, 256> searchText_{};
            std::array<char, 256> locationSearchText_{};
            std::array<char, 128> pluginFilter_{};
            std::array<char, 128> locationFilter_{};
            std::array<char, 128> factionOptionSearch_{};
            std::array<char, 128> keywordOptionSearch_{};
            std::array<char, 128> touchingPluginSearch_{};
            std::array<char, 128> originalPluginSearch_{};
            std::array<char, 128> winningPluginSearch_{};
            std::array<char, 128> classOptionSearch_{};
            std::array<char, 128> voiceTypeOptionSearch_{};
            std::array<char, 128> combatStyleOptionSearch_{};
            std::array<char, 128> favoriteListSearch_{};
            std::array<char, 128> recentListSearch_{};
            std::array<char, 128> trackedListSearch_{};
            std::array<char, 256> inspectorSearchText_{};
            std::vector<std::string> selectedPluginFilters_;
            std::vector<std::string> touchingPluginFilters_;
            std::vector<std::string> originalPluginFilters_;
            std::vector<std::string> winningPluginFilters_;
            std::string exactLocationFilter_;
            TextPickerOptionCache pluginOptions_;
            TextPickerOptionCache locationOptions_;
            TextPickerOptionCache touchingPluginOptions_;
            TextPickerOptionCache originalPluginOptions_;
            TextPickerOptionCache winningPluginOptions_;
            std::vector<RecordFilterOption> factionFilterOptions_;
            std::vector<RecordFilterOption> keywordFilterOptions_;
            std::vector<RecordFilterOption> classFilterOptions_;
            std::vector<RecordFilterOption> voiceTypeFilterOptions_;
            std::vector<RecordFilterOption> combatStyleFilterOptions_;
            RecordOptionMatches visibleFactionOptions_;
            RecordOptionMatches visibleKeywordOptions_;
            RecordOptionMatches visibleClassOptions_;
            RecordOptionMatches visibleVoiceTypeOptions_;
            RecordOptionMatches visibleCombatStyleOptions_;
            std::vector<char> keyboardDraft_;
            std::string controllerBackup_;
            std::vector<NpcSnapshot> controllerResultsBackup_;
            std::vector<LocationSnapshot> controllerLocationResultsBackup_;
            std::vector<std::string> controllerSuggestionsBackup_;
            std::size_t controllerResultTotalBackup_{0};
            std::size_t controllerResultTextMatchTotalBackup_{0};
            std::size_t controllerLocationResultTotalBackup_{0};
            std::string controllerSearchErrorBackup_;
            SearchRun controllerSearchRunBackup_{SearchRun::Preview};
            std::string searchError_;
            std::string locationSearchError_;
            std::string settingsStatus_;
            std::string indexRefreshStatus_;
            std::string uninstallStatus_;
            std::string savedEntriesStatus_;
            mutable std::mutex commandStatusMutex_;
            mutable std::mutex locationStatusMutex_;
            mutable std::mutex enabledStateMutex_;
            std::string commandStatus_;
            std::string locationStatus_;
            std::vector<NpcSnapshot> results_;
            std::vector<LocationSnapshot> locationResults_;
            std::vector<LocationSnapshot> searchLocationResults_;
            std::vector<NpcSnapshot> inspectorResults_;
            std::vector<std::string> searchSuggestions_;
            std::optional<PendingEnabledState> pendingEnabledState_;
            std::size_t resultTotal_{0};
            std::size_t resultTextMatchTotal_{0};
            std::size_t locationResultTotal_{0};
            std::size_t searchLocationResultTotal_{0};
            SearchRefreshState searchRefreshState_;
            SearchRefreshState locationSearchRefreshState_;
            std::optional<NpcSnapshot> selected_;
            std::optional<LocationSnapshot> selectedLocation_;
            std::optional<LocationSnapshot> pendingLocationTravel_;
            std::optional<ContextualMovementAction> pendingContextualMovement_;
            std::optional<RecordedCellSnapshot> pendingRecordedCell_;
            std::uint32_t pendingContextualNpcRuntimeID_{0};
            std::optional<CommandKind> pendingCommand_;
            std::uint32_t pendingCommandRuntimeID_{0};
            std::array<std::array<char, 65>, kCustomCommandSlotCount> customCommandNameBuffers_{};
            std::array<std::array<char, 513>, kCustomCommandSlotCount> customCommandTextBuffers_{};
            bool customCommandBuffersLoaded_{false};
            std::uint64_t seenIndexSession_{static_cast<std::uint64_t>(-1)};
            std::uint64_t seenIndexRevision_{static_cast<std::uint64_t>(-1)};
            std::uint64_t recordOptionsSession_{static_cast<std::uint64_t>(-1)};
            std::uint64_t recordOptionsRevision_{static_cast<std::uint64_t>(-1)};
            std::uint64_t inspectorIndexSession_{static_cast<std::uint64_t>(-1)};
            std::uint64_t inspectorIndexRevision_{static_cast<std::uint64_t>(-1)};
            std::atomic_uint64_t pendingSelectionSerial_{0};
            std::uint32_t seenTargetFormID_{0};
            TargetSource selectedSource_{TargetSource::None};
            int sortIndex_{0};
            int locationSortIndex_{0};
            std::uint64_t randomSeed_{0};
            int aliveFilter_{0};
            int enabledFilter_{0};
            int teammateFilter_{0};
            int potentialFollowerFilter_{0};
            int loadedFilter_{0};
            std::string raceFilter_;
            bool unknownRaceOnly_{false};
            int sexFilter_{0};
            int essentialFilter_{0};
            int protectedFilter_{0};
            int recordedCellFilter_{0};
            int spatialKindFilter_{0};
            int spatialFreshnessFilter_{0};
            std::uint32_t worldspaceFilterFormID_{0};
            bool unknownWorldspaceOnly_{false};
            std::string worldspaceFilterLabel_;
            std::optional<RecordFilterSelection> factionFilter_;
            bool unknownFactionsOnly_{false};
            std::string factionFilterLabel_;
            std::optional<RecordFilterSelection> baseKeywordFilter_;
            bool unknownBaseKeywordsOnly_{false};
            std::string baseKeywordFilterLabel_;
            int multiplePluginRecordsFilter_{0};
            int minimumPluginRecordCount_{0};
            int maximumPluginRecordCount_{0};
            std::optional<RecordFilterSelection> classFilter_;
            bool unknownClassOnly_{false};
            std::string classFilterLabel_;
            std::optional<RecordFilterSelection> voiceTypeFilter_;
            bool unknownVoiceTypeOnly_{false};
            std::string voiceTypeFilterLabel_;
            std::optional<RecordFilterSelection> combatStyleFilter_;
            bool unknownCombatStyleOnly_{false};
            std::string combatStyleFilterLabel_;
            int levelScalingFilter_{0};
            bool factionOptionResultsDirty_{true};
            bool keywordOptionResultsDirty_{true};
            bool classOptionResultsDirty_{true};
            bool voiceTypeOptionResultsDirty_{true};
            bool combatStyleOptionResultsDirty_{true};
            ListPaginationState favoriteListPagination_{};
            ListPaginationState recentListPagination_{};
            ListPaginationState trackedListPagination_{};
            bool ascending_{true};
            bool locationAscending_{true};
            bool locationSortUiDirty_{false};
            bool favoritesOnly_{false};
            bool trackedOnly_{false};
            bool sameLocationOnly_{false};
            SearchContent searchContent_{SearchContent::NpcsOnly};
            ResultSectionOrder resultSectionOrder_{ResultSectionOrder::NpcsFirst};
            bool includeGeneric_{false};
            int availabilityFilter_{0};
            bool genericOnly_{false};
            bool genericAutoContext_{false};
            bool searchAfterIndexRefresh_{false};
            bool searchSortUiDirty_{false};
            float searchPaneRatio_{0.46F};
            float locationPaneRatio_{0.55F};
            bool openCommandConfirmation_{false};
            bool openTrackingWarning_{false};
            bool openPrepareForUninstall_{false};
            bool openLocationTravelConfirmation_{false};
            bool openContextualMovementConfirmation_{false};
            std::uint32_t columnLayoutResetCount_{0};
            std::optional<ResultDensity> searchTableDensity_;
            std::optional<ResultDensity> locationTableDensity_;
            bool openControllerKeyboard_{false};
            bool locationTravelArmed_{false};
            LocationTravelGate locationTravelGate_;
            std::uint64_t locationTravelGeneration_{0};
            LocationTravelGate contextualMovementGate_;
            std::uint64_t contextualMovementGeneration_{0};
            bool contextualMovementArmed_{false};
            bool commandsBlocked_{false};
            ManualRefreshState manualRefreshState_{ManualRefreshState::Idle};
            std::uint64_t manualRefreshSession_{0};
            std::uint64_t manualRefreshRevision_{0};
            UninstallPhase uninstallPhase_{UninstallPhase::Idle};
            std::atomic_bool sessionResetRequested_{false};
            std::atomic_bool frameworkOpen_{false};
        };
    }
}
