#pragma once

#include "Vanguard/Core/UIPanel.h"
#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include <string>
#include <vector>
#include <functional>

// Forward declare ImGui types
struct ImVec4;

namespace Vanguard::core
{
    class InputSubsystem;  // Forward declaration
}

namespace Vanguard::editor
{
    /**
     * @brief Professional Asset Browser panel for asset management
     * 
     * Features:
     * - Asset listing with icons based on asset type
     * - Directory navigation with breadcrumbs
     * - Search and filtering by type
     * - Grid and list view modes
     * - Integration with AssetRegistrySubsystem
     * - Drag & drop support for assets
     */
    class AssetBrowserPanel : public core::UIPanel
    {
    public:
        AssetBrowserPanel(core::SubsystemManager* subsystemManager);
        ~AssetBrowserPanel() override = default;

        void OnRender() override;
        const char* GetPanelName() const override { return "AssetBrowser"; }

    private:
        // === Rendering Methods ===
        void RenderToolbar();
        void RenderFolderTree();
        void RenderFolderTreeNode(const std::string& virtualPath, const std::string& displayName);
        void RenderSearchBar();
        void RenderAssetGrid();
        void RenderAssetListView();
        void RenderContextMenu();
        
        // === Helper Methods ===
        void NavigateToDirectory(const std::string& path);
        void RefreshAssets();
        void BuildFolderHierarchy();
        void DeleteSelectedAssets();
        bool IsAssetSelected(const std::string& virtualPath) const;
        void ToggleAssetSelection(const std::string& virtualPath, bool ctrlHeld);
        void ClearSelection();
        const char* GetIconForAssetType(core::EAssetType type) const;
        ImVec4 GetColorForAssetType(core::EAssetType type) const;
        std::vector<const core::AssetMetadata*> GetFilteredAssets() const;
        std::vector<std::string> GetSubdirectories(const std::string& path) const;
        std::vector<std::string> GetImmediateSubdirectories(const std::string& path) const;
        
        // === Asset Rename ===
        void StartRenamingAsset(const std::string& virtualPath);
        void ApplyRename();
        void CancelRename();
        
        // === Folder Rename ===
        void StartRenamingFolder(const std::string& virtualPath);
        void ApplyFolderRename();
        void CancelFolderRename();
        
        // === File Import ===
        void ImportFilesToCurrentDirectory();
        
        // === Folder Creation ===
        void CreateFolderInCurrentDirectory();
        void CreateFolderInDirectory(const std::string& virtualPath);
        void DeleteFolder(const std::string& virtualPath);
        
        // === Event Handlers ===
        void OnAssetDiscovered(const std::string& path, core::EAssetType type);
        void OnAssetRemoved(const std::string& path);
        void OnAssetModified(const std::string& path);
        void OnAssetRegistryScanned(size_t assetCount);

    private:
        // === State ===
        std::string m_CurrentDirectory;
        std::string m_SearchQuery;
        core::EAssetType m_FilterType;
        
        enum class ViewMode { Grid, List };
        ViewMode m_ViewMode;
        
        float m_ThumbnailSize;
        float m_GridSpacing;
        
        // === Asset Registry Reference ===
        core::AssetRegistrySubsystem* m_AssetRegistry;
        
        // === Input Subsystem Reference ===
        core::InputSubsystem* m_InputSubsystem;
        
        // === Cached Data ===
        std::vector<const core::AssetMetadata*> m_CachedAssets;
        std::vector<std::string> m_AllFolders;  // All discovered folders
        bool m_NeedsRefresh;
        bool m_NeedsFolderRebuild;
        
        // === Selection State ===
        std::vector<std::string> m_SelectedAssetPaths;  // Multiple selection support
        std::string m_LastClickedAssetPath;  // For shift-click range selection
        
        // === Rename State ===
        std::string m_RenamingAssetPath;  // Path of asset being renamed
        char m_RenameBuffer[256];  // Buffer for new name input
        bool m_RenameJustActivated;  // Flag to set keyboard focus
        
        // === Folder Rename State ===
        std::string m_RenamingFolderPath;  // Virtual path of folder being renamed
        char m_FolderRenameBuffer[256];  // Buffer for folder name input
        bool m_FolderRenameJustActivated;  // Flag to set keyboard focus
        
        // === Delegate Handles (for unsubscribing) ===
        core::DelegateHandle m_AssetDiscoveredHandle;
        core::DelegateHandle m_AssetRemovedHandle;
        core::DelegateHandle m_AssetModifiedHandle;
        core::DelegateHandle m_AssetRegistryScannedHandle;
    };

} // namespace Vanguard::editor
