#include "Panels/AssetBrowserPanel.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/KeyCodes.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/FileSystem.h"
#include <imgui.h>
#include <IconsFontAwesome6.h>
#include <filesystem>
#include <algorithm>
#include <unordered_set>

namespace Vanguard::editor
{
    AssetBrowserPanel::AssetBrowserPanel(core::SubsystemManager* subsystemManager)
        : m_CurrentDirectory("/content")  // Start at root
        , m_SearchQuery("")
        , m_FilterType(core::EAssetType::Unknown)
        , m_ViewMode(ViewMode::Grid)
        , m_ThumbnailSize(80.0f)
        , m_GridSpacing(16.0f)
        , m_AssetRegistry(nullptr)
        , m_InputSubsystem(nullptr)
        , m_NeedsRefresh(true)
        , m_NeedsFolderRebuild(true)
        , m_RenamingAssetPath("")
        , m_RenameJustActivated(false)
        , m_RenamingFolderPath("")
        , m_FolderRenameJustActivated(false)
    {
        // Initialize rename buffer
        m_RenameBuffer[0] = '\0';
        m_FolderRenameBuffer[0] = '\0';
        // Get Asset Registry reference from provided subsystem manager
        m_AssetRegistry = subsystemManager->GetSubsystem<core::AssetRegistrySubsystem>();
        
        // Get Input Subsystem for keyboard input
        m_InputSubsystem = subsystemManager->GetSubsystem<core::InputSubsystem>();
        
        VG_CORE_INFO("AssetBrowserPanel: Starting at virtual path = {}", m_CurrentDirectory);
        
        // Subscribe to asset registry events for automatic updates using lambdas
        m_AssetDiscoveredHandle = m_AssetRegistry->OnAssetDiscovered.AddLambda(
            [this](const std::string& path, core::EAssetType type) {
                OnAssetDiscovered(path, type);
            }
        );
        m_AssetRemovedHandle = m_AssetRegistry->OnAssetRemoved.AddLambda(
            [this](const std::string& path) {
                OnAssetRemoved(path);
            }
        );
        m_AssetModifiedHandle = m_AssetRegistry->OnAssetModified.AddLambda(
            [this](const std::string& path) {
                OnAssetModified(path);
            }
        );
        m_AssetRegistryScannedHandle = m_AssetRegistry->OnAssetRegistryScanned.AddLambda(
            [this](size_t assetCount) {
                OnAssetRegistryScanned(assetCount);
            }
        );
        
        VG_CORE_INFO("AssetBrowserPanel initialized");
    }

    void AssetBrowserPanel::OnRender()
    {
        ImGui::Begin("Asset Browser");
        
        RenderToolbar();
        ImGui::Separator();
        
        // Two-panel layout: Folder tree on left, assets on right
        // Disable scrolling on the main panel container so header doesn't scroll
        ImGui::BeginChild("LeftPanel", ImVec2(250, 0), true, ImGuiWindowFlags_NoScrollbar);
        RenderFolderTree();
        ImGui::EndChild();
        
        ImGui::SameLine();
        
        ImGui::BeginChild("RightPanel", ImVec2(0, 0), true);
        
        // Handle delete key for selected assets
        // Use ImGui's keyboard input system for better integration with UI focus
        bool anyWindowFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_RootWindow);
        bool rootFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootWindow);
        bool childFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
        
        // Check if ImGui wants text input (typing in a text field)
        // Note: We don't check WantCaptureKeyboard because NavEnableKeyboard makes it always true
        bool imguiWantsKeyboard = ImGui::GetIO().WantCaptureKeyboard;
        bool imguiWantsTextInput = ImGui::GetIO().WantTextInput;
        
        // Use ImGui's IsKeyPressed which respects input field focus
        bool deleteKeyPressed = ImGui::IsKeyPressed(ImGuiKey_Delete, false);
        bool deleteKeyDown = ImGui::IsKeyDown(ImGuiKey_Delete);
        
        // Verbose debug logging
        static bool lastDeleteState = false;
        static int frameCounter = 0;
        frameCounter++;
        
        if (deleteKeyPressed != lastDeleteState)
        {
            VG_CORE_INFO("=== DELETE KEY STATE CHANGE (Frame {}) ===", frameCounter);
            VG_CORE_INFO("  deleteKeyPressed: {}", deleteKeyPressed);
            VG_CORE_INFO("  deleteKeyDown: {}", deleteKeyDown);
            VG_CORE_INFO("  anyWindowFocused: {}", anyWindowFocused);
            VG_CORE_INFO("  rootFocused: {}", rootFocused);
            VG_CORE_INFO("  childFocused: {}", childFocused);
            VG_CORE_INFO("  imguiWantsKeyboard: {}", imguiWantsKeyboard);
            VG_CORE_INFO("  imguiWantsTextInput: {}", imguiWantsTextInput);
            VG_CORE_INFO("  selectedAssets: {}", m_SelectedAssetPaths.size());
            lastDeleteState = deleteKeyPressed;
        }
        
        // Only process delete if window is focused and NOT typing in text field
        // NOTE: We check WantTextInput instead of WantCaptureKeyboard because
        // NavEnableKeyboard causes WantCaptureKeyboard to always be true
        if (anyWindowFocused && !imguiWantsTextInput && deleteKeyPressed && !m_SelectedAssetPaths.empty())
        {
            VG_CORE_INFO("DELETE TRIGGERED! Deleting {} assets", m_SelectedAssetPaths.size());
            DeleteSelectedAssets();
        }
        
        // Refresh cached data if needed
        if (m_NeedsRefresh)
        {
            RefreshAssets();
            m_NeedsRefresh = false;
        }
        
        if (m_NeedsFolderRebuild)
        {
            BuildFolderHierarchy();
            m_NeedsFolderRebuild = false;
        }
        
        RenderSearchBar();
        ImGui::Separator();
        
        // Main content area
        if (m_ViewMode == ViewMode::Grid)
        {
            RenderAssetGrid();
        }
        else
        {
            RenderAssetListView();
        }
        
        ImGui::EndChild();
        
        RenderContextMenu();
        
        ImGui::End();
    }

    void AssetBrowserPanel::RenderToolbar()
    {
        // Refresh button
        if (ImGui::Button(ICON_FA_ARROW_ROTATE_RIGHT " Refresh"))
        {
            m_AssetRegistry->ScanContentDirectory(true);
            m_NeedsRefresh = true;
            m_NeedsFolderRebuild = true;
        }
        
        ImGui::SameLine();
        
        // Import button
        if (ImGui::Button(ICON_FA_FILE_IMPORT " Import"))
        {
            ImportFilesToCurrentDirectory();
        }
        
        ImGui::SameLine();
        
        // Current path display
        ImGui::TextDisabled("Current: %s", m_CurrentDirectory.c_str());
        
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 200.0f);
        
        // View mode toggle
        if (ImGui::Button(m_ViewMode == ViewMode::Grid ? ICON_FA_GRIP " Grid" : ICON_FA_LIST " List"))
        {
            m_ViewMode = (m_ViewMode == ViewMode::Grid) ? ViewMode::List : ViewMode::Grid;
        }
        
        ImGui::SameLine();
        
        // Thumbnail size slider (only for grid view)
        if (m_ViewMode == ViewMode::Grid)
        {
            ImGui::SetNextItemWidth(100.0f);
            ImGui::SliderFloat("##ThumbnailSize", &m_ThumbnailSize, 64.0f, 128.0f, "%.0f");
        }
    }

    void AssetBrowserPanel::RenderFolderTree()
    {
        ImGui::Text(ICON_FA_FOLDER_TREE " Folders");
        ImGui::Separator();
        ImGui::Dummy(ImVec2(0.0f, 10.0f));
        
        // Check if content directory is available
        std::filesystem::path contentDir = m_AssetRegistry->GetContentDirectory();
        if (contentDir.empty())
        {
            ImGui::TextDisabled("No project loaded");
            return;
        }
        
        // Push style for better tree spacing
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 4.0f));
        
        if (!m_AllFolders.empty())
        {
            // Manually render root "content" node to control scrolling behavior
            // We want "Folders" header and "content" node to be fixed, 
            // and only children of content to be scrollable.
            
            const std::string rootPath = "/content";
            const std::string displayName = "content";
            
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | 
                                       ImGuiTreeNodeFlags_OpenOnDoubleClick | 
                                       ImGuiTreeNodeFlags_SpanAvailWidth |
                                       ImGuiTreeNodeFlags_DefaultOpen;
            
            // Highlight if this is the current directory
            if (rootPath == m_CurrentDirectory)
            {
                flags |= ImGuiTreeNodeFlags_Selected;
            }
            
            // Render root node
            bool nodeOpen = ImGui::TreeNodeEx(rootPath.c_str(), flags, "%s %s", ICON_FA_FOLDER, displayName.c_str());
            
            // Click to navigate
            if (ImGui::IsItemClicked())
            {
                NavigateToDirectory(rootPath);
            }
            
            // Context menu for root (only New Folder allowed)
            std::string folderContextMenuId = "FolderContext##" + rootPath;
            if (ImGui::BeginPopupContextItem(folderContextMenuId.c_str()))
            {
                if (ImGui::MenuItem(ICON_FA_FOLDER_PLUS " New Folder"))
                {
                    CreateFolderInDirectory(rootPath);
                }
                ImGui::EndPopup();
            }
            
            if (nodeOpen)
            {
                // Create a child window for the scrollable content area
                // Leave 0 for size to take up remaining space
                ImGui::BeginChild("FolderTreeScrollRegion", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
                
                auto subdirs = GetImmediateSubdirectories(rootPath);
                for (const auto& subdir : subdirs)
                {
                    // Extract display name from path
                    std::string subdirName = subdir;
                    size_t lastSlash = subdirName.find_last_of('/');
                    if (lastSlash != std::string::npos)
                        subdirName = subdirName.substr(lastSlash + 1);
                    
                    RenderFolderTreeNode(subdir, subdirName);
                }
                
                ImGui::EndChild();
                ImGui::TreePop();
            }
        }
        else
        {
            ImGui::TextDisabled("No folders found");
            if (ImGui::Button("Rebuild Folder Tree"))
            {
                m_NeedsFolderRebuild = true;
            }
        }
        
        ImGui::PopStyleVar(2);
    }
    
    void AssetBrowserPanel::RenderFolderTreeNode(const std::string& virtualPath, const std::string& displayName)
    {
        auto subdirs = GetImmediateSubdirectories(virtualPath);
        bool hasChildren = !subdirs.empty();
        bool isBeingRenamed = (virtualPath == m_RenamingFolderPath);
        
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | 
                                   ImGuiTreeNodeFlags_OpenOnDoubleClick | 
                                   ImGuiTreeNodeFlags_SpanAvailWidth;
        
        // Expand root content folder by default
        if (virtualPath == "/content")
        {
            flags |= ImGuiTreeNodeFlags_DefaultOpen;
        }
        
        // Highlight if this is the current directory
        if (virtualPath == m_CurrentDirectory)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }
        
        // Leaf node if no children
        if (!hasChildren)
        {
            flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        }

        // Auto-expand if a child is being renamed (so we can see the new folder)
        if (!m_RenamingFolderPath.empty() && hasChildren)
        {
             // Check if this folder is a parent of the renaming folder
             // e.g. virtualPath="/content", m_RenamingFolderPath="/content/NewFolder"
             if (m_RenamingFolderPath.length() > virtualPath.length() && 
                 m_RenamingFolderPath.find(virtualPath) == 0 &&
                 m_RenamingFolderPath[virtualPath.length()] == '/')
             {
                 ImGui::SetNextItemOpen(true);
             }
        }
        
        // Render the tree node normally first
        bool nodeOpen = false;
        
        if (!isBeingRenamed)
        {
            // Normal rendering
            nodeOpen = ImGui::TreeNodeEx(virtualPath.c_str(), flags, "%s %s", ICON_FA_FOLDER, displayName.c_str());
            
            // Click to navigate
            if (ImGui::IsItemClicked())
            {
                NavigateToDirectory(virtualPath);
            }
            
            // Context menu on right-click for folders
            std::string folderContextMenuId = "FolderContext##" + virtualPath;
            if (ImGui::BeginPopupContextItem(folderContextMenuId.c_str()))
            {
                if (ImGui::MenuItem(ICON_FA_FOLDER_PLUS " New Folder"))
                {
                    CreateFolderInDirectory(virtualPath);
                }
                
                // Don't allow renaming the root content folder
                if (virtualPath != "/content")
                {
                    if (ImGui::MenuItem(ICON_FA_PEN_TO_SQUARE " Rename"))
                    {
                        StartRenamingFolder(virtualPath);
                    }
                    
                    if (ImGui::MenuItem(ICON_FA_TRASH " Delete"))
                    {
                        DeleteFolder(virtualPath);
                    }
                    

                }
                
                ImGui::EndPopup();
            }
        }
        else
        {
            // During rename: show tree with just icon, input below
            nodeOpen = ImGui::TreeNodeEx(virtualPath.c_str(), flags, "%s", ICON_FA_FOLDER);
            
            // Show rename input right after the tree node, indented to match
            ImGui::SetNextItemWidth(150.0f);
            
            if (m_FolderRenameJustActivated)
            {
                ImGui::SetKeyboardFocusHere();
            }
            
            ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;
            if (ImGui::InputText("##FolderRename", m_FolderRenameBuffer, sizeof(m_FolderRenameBuffer), inputFlags))
            {
                ApplyFolderRename();
            }
            
            // Cancel on Escape
            if (ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape))
            {
                CancelFolderRename();
            }
            
            // Apply rename if user clicks outside (but not on the first frame)
            if (!ImGui::IsItemActive() && !ImGui::IsItemFocused() && !m_FolderRenameJustActivated)
            {
                ApplyFolderRename();
            }
            
            // Reset the activation flag
            if (m_FolderRenameJustActivated)
            {
                m_FolderRenameJustActivated = false;
            }
        }
        
        // Render children
        if (nodeOpen && hasChildren)
        {
            for (const auto& subdir : subdirs)
            {
                // Extract display name from path
                std::string subdirName = subdir;
                size_t lastSlash = subdirName.find_last_of('/');
                if (lastSlash != std::string::npos)
                    subdirName = subdirName.substr(lastSlash + 1);
                
                RenderFolderTreeNode(subdir, subdirName);
            }
            ImGui::TreePop();
        }
    }

    void AssetBrowserPanel::RenderSearchBar()
    {
        ImGui::SetNextItemWidth(250.0f);
        char buffer[256];
        strncpy_s(buffer, m_SearchQuery.c_str(), sizeof(buffer) - 1);
        buffer[sizeof(buffer) - 1] = '\0';
        
        if (ImGui::InputTextWithHint("##Search", ICON_FA_MAGNIFYING_GLASS " Search assets...", buffer, sizeof(buffer)))
        {
            m_SearchQuery = buffer;
        }
        
        ImGui::SameLine();
        
        // Type filter dropdown
        const char* filterNames[] = {
            ICON_FA_LAYER_GROUP " All Types",
            ICON_FA_IMAGE " Textures",
            ICON_FA_CUBE " Static Meshes",
            ICON_FA_VOLUME_HIGH " Audio",
            ICON_FA_PALETTE " Materials",
            ICON_FA_MAP " Levels"
        };
        
        static int selectedFilter = 0;
        if (ImGui::Combo("##TypeFilter", &selectedFilter, filterNames, IM_ARRAYSIZE(filterNames)))
        {
            const core::EAssetType filterTypes[] = {
                core::EAssetType::Unknown,  // All
                core::EAssetType::Texture,
                core::EAssetType::StaticMesh,
                core::EAssetType::Audio,
                core::EAssetType::Material,
                core::EAssetType::Level
            };
            m_FilterType = filterTypes[selectedFilter];
        }
    }

    void AssetBrowserPanel::RenderAssetGrid()
    {
        auto filteredAssets = GetFilteredAssets();
        
        ImGui::BeginChild("AssetGridRegion");
        
        float panelWidth = ImGui::GetContentRegionAvail().x;
        int columnCount = static_cast<int>(panelWidth / (m_ThumbnailSize + m_GridSpacing));
        if (columnCount < 1) columnCount = 1;
        
        // Render assets  
        for (const auto* asset : filteredAssets)
        {
            ImGui::PushID(asset->Id.UUID);
            ImGui::BeginGroup();
            
            const char* icon = GetIconForAssetType(asset->Type);
            ImVec4 color = GetColorForAssetType(asset->Type);
            
            ImVec2 buttonSize(m_ThumbnailSize, m_ThumbnailSize);
            
            bool isSelected = IsAssetSelected(asset->Id.VirtualPath);
            
            // Enhanced selection visual feedback
            if (isSelected)
            {
                // Brighten the color more prominently for selected items
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(color.x * 1.5f, color.y * 1.5f, color.z * 1.5f, 0.8f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color.x * 1.6f, color.y * 1.6f, color.z * 1.6f, 0.9f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color.x * 1.7f, color.y * 1.7f, color.z * 1.7f, 1.0f));
            }
            else
            {
                ImGui::PushStyleColor(ImGuiCol_Button, color);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color.x * 1.2f, color.y * 1.2f, color.z * 1.2f, color.w));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color.x * 1.4f, color.y * 1.4f, color.z * 1.4f, color.w));
            }
            
            ImVec2 cursorPos = ImGui::GetCursorPos();
            
            // Render the button
            bool buttonClicked = ImGui::Button(("##" + std::to_string(asset->Id.UUID)).c_str(), buttonSize);
            
            // Pop the 3 style colors we pushed
            ImGui::PopStyleColor(3);
            
            // Draw selection border if selected
            if (isSelected)
            {
                ImDrawList* drawList = ImGui::GetWindowDrawList();
                ImVec2 rectMin = ImGui::GetItemRectMin();
                ImVec2 rectMax = ImGui::GetItemRectMax();
                
                // Draw a bright border around the selected asset
                drawList->AddRect(
                    ImVec2(rectMin.x - 2, rectMin.y - 2),
                    ImVec2(rectMax.x + 2, rectMax.y + 2),
                    IM_COL32(255, 200, 100, 255),  // Bright orange/yellow border
                    4.0f,   // Corner rounding
                    0,      // Flags
                    3.0f    // Thickness
                );
            }
            
            // Handle selection on click
            if (buttonClicked)
            {
                bool ctrlHeld = ImGui::GetIO().KeyCtrl;
                ToggleAssetSelection(asset->Id.VirtualPath, ctrlHeld);
                VG_CORE_INFO("Selected asset: {}", asset->Name);
            }
            
            // Double-click to open
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
            {
                VG_CORE_INFO("Opening asset: {}", asset->Name);
            }
            
            // Drag source
            if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
            {
                ImGui::SetDragDropPayload("ASSET_BROWSER_ITEM", asset->Id.VirtualPath.c_str(), asset->Id.VirtualPath.size() + 1);
                ImGui::Text("%s %s", icon, asset->Name.c_str());
                ImGui::EndDragDropSource();
            }
            
            // Render icon centered on top of button (overlay)
            ImVec2 iconTextPos = ImVec2(
                cursorPos.x + m_ThumbnailSize * 0.5f,
                cursorPos.y + m_ThumbnailSize * 0.5f
            );
            
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImVec2 screenPos = ImGui::GetWindowPos();
            screenPos.x += iconTextPos.x;
            screenPos.y += iconTextPos.y;
            
            // Calculate icon size and draw centered
            float iconScale = 0.4f;
            ImGui::PushFont(ImGui::GetFont());
            ImGui::SetWindowFontScale(iconScale);
            ImVec2 iconSize = ImGui::CalcTextSize(icon);
            ImVec2 iconDrawPos = ImVec2(screenPos.x - iconSize.x * 0.5f, screenPos.y - iconSize.y * 0.5f);
            drawList->AddText(ImGui::GetFont(), ImGui::GetFontSize(), iconDrawPos, ImGui::GetColorU32(ImGuiCol_Text), icon);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::PopFont();
            
            // Asset label with type - centered
            // Check if this asset is being renamed
            bool isBeingRenamed = (asset->Id.VirtualPath == m_RenamingAssetPath);
            
            if (isBeingRenamed)
            {
                // Show inline rename input
                ImGui::SetNextItemWidth(m_ThumbnailSize);
                ImGui::SetCursorPosX(cursorPos.x);
                
                if (m_RenameJustActivated)
                {
                    ImGui::SetKeyboardFocusHere();
                }
                
                ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll;
                if (ImGui::InputText("##Rename", m_RenameBuffer, sizeof(m_RenameBuffer), flags))
                {
                    ApplyRename();
                }
                
                // Cancel on Escape
                if (ImGui::IsItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape))
                {
                    CancelRename();
                }
                
                // Apply rename if user clicks outside (but not on the first frame)
                if (!ImGui::IsItemActive() && !ImGui::IsItemFocused() && !m_RenameJustActivated)
                {
                    ApplyRename();
                }
                
                // Reset the activation flag AFTER the auto-cancel check
                if (m_RenameJustActivated)
                {
                    m_RenameJustActivated = false;
                }
            }
            else
            {
                // Normal label display
                std::string label = asset->Name;
                if (label.length() > 15)
                    label = label.substr(0, 12) + "...";
                
                // Center the name text
                float nameWidth = ImGui::CalcTextSize(label.c_str()).x;
                float nameOffset = (m_ThumbnailSize - nameWidth) * 0.5f;
                if (nameOffset > 0)
                    ImGui::SetCursorPosX(cursorPos.x + nameOffset);
                ImGui::Text("%s", label.c_str());
            }
            
            // Center the type text
            const char* typeStr = core::AssetTypeToString(asset->Type);
            float typeWidth = ImGui::CalcTextSize(typeStr).x;
            float typeOffset = (m_ThumbnailSize - typeWidth) * 0.5f;
            if (typeOffset > 0)
                ImGui::SetCursorPosX(cursorPos.x + typeOffset);
            ImGui::TextDisabled("%s", typeStr);
            
            ImGui::EndGroup();
            
            // Tooltip on hover
            if (ImGui::IsItemHovered())
            {
                ImGui::BeginTooltip();
                ImGui::Text("%s %s", icon, asset->Name.c_str());
                ImGui::Separator();
                ImGui::Text("Type: %s", core::AssetTypeToString(asset->Type));
                ImGui::Text("Size: %.2f KB", asset->FileSize / 1024.0f);
                ImGui::Text("Path: %s", asset->Id.VirtualPath.c_str());
                ImGui::EndTooltip();
            }
            
            // Context menu on right-click
            std::string contextMenuId = "AssetContext##" + std::to_string(asset->Id.UUID);
            if (ImGui::BeginPopupContextItem(contextMenuId.c_str()))
            {
                // Ensure this asset is selected when opening context menu
                if (!IsAssetSelected(asset->Id.VirtualPath))
                {
                    ToggleAssetSelection(asset->Id.VirtualPath, false);
                }
                
                if (ImGui::MenuItem(ICON_FA_TRASH " Delete", "Del"))
                {
                    VG_CORE_INFO("Context menu: Delete selected");
                    DeleteSelectedAssets();
                }
                
                if (m_SelectedAssetPaths.size() == 1)
                {
                    if (ImGui::MenuItem(ICON_FA_PEN_TO_SQUARE " Rename"))
                    {
                        StartRenamingAsset(m_SelectedAssetPaths[0]);
                    }
                    
                    ImGui::Separator();
                    
                    if (ImGui::MenuItem(ICON_FA_COPY " Copy Path"))
                    {
                        ImGui::SetClipboardText(m_SelectedAssetPaths[0].c_str());
                    }
                }
                else if (m_SelectedAssetPaths.size() > 1)
                {
                    ImGui::TextDisabled("%zu assets selected", m_SelectedAssetPaths.size());
                }
                
                ImGui::EndPopup();
            }
            
            ImGui::PopID();
            
            // Grid layout
            float lastButtonX = ImGui::GetItemRectMax().x;
            float nextButtonX = lastButtonX + m_GridSpacing;
            if (nextButtonX < panelWidth)
                ImGui::SameLine();
        }
        
        ImGui::EndChild();
    }

    void AssetBrowserPanel::RenderAssetListView()
    {
        auto filteredAssets = GetFilteredAssets();
        
        ImGui::BeginChild("AssetListRegion");
        
        if (ImGui::BeginTable("AssetTable", 4, ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter))
        {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 80.0f);
            ImGui::TableSetupColumn("Modified", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableHeadersRow();
            
            for (const auto* asset : filteredAssets)
            {
                ImGui::PushID(asset->Id.UUID);
                
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                
                const char* icon = GetIconForAssetType(asset->Type);
                bool isSelected = IsAssetSelected(asset->Id.VirtualPath);
                
                if (ImGui::Selectable((std::string(icon) + " " + asset->Name).c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns))
                {
                    bool ctrlHeld = ImGui::GetIO().KeyCtrl;
                    ToggleAssetSelection(asset->Id.VirtualPath, ctrlHeld);
                }
                
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
                {
                    VG_CORE_INFO("Opening asset: {}", asset->Name);
                }
                
                // Context menu on right-click
                std::string contextMenuId = "AssetListContext##" + std::to_string(asset->Id.UUID);
                if (ImGui::BeginPopupContextItem(contextMenuId.c_str()))
                {
                    // Ensure this asset is selected when opening context menu
                    if (!IsAssetSelected(asset->Id.VirtualPath))
                    {
                        ToggleAssetSelection(asset->Id.VirtualPath, false);
                    }
                    
                    if (ImGui::MenuItem(ICON_FA_TRASH " Delete", "Del"))
                    {
                        VG_CORE_INFO("Context menu: Delete selected");
                        DeleteSelectedAssets();
                    }
                    
                    if (m_SelectedAssetPaths.size() == 1)
                    {
                        if (ImGui::MenuItem(ICON_FA_PEN_TO_SQUARE " Rename"))
                        {
                            StartRenamingAsset(m_SelectedAssetPaths[0]);
                        }
                        
                        ImGui::Separator();
                        
                        if (ImGui::MenuItem(ICON_FA_COPY " Copy Path"))
                        {
                            ImGui::SetClipboardText(m_SelectedAssetPaths[0].c_str());
                        }
                    }
                    else if (m_SelectedAssetPaths.size() > 1)
                    {
                        ImGui::TextDisabled("%zu assets selected", m_SelectedAssetPaths.size());
                    }
                    
                    ImGui::EndPopup();
                }
                
                ImGui::TableNextColumn();
                ImGui::Text("%s", core::AssetTypeToString(asset->Type));
                
                ImGui::TableNextColumn();
                ImGui::Text("%.1f KB", asset->FileSize / 1024.0f);
                
                ImGui::TableNextColumn();
                // TODO: Format timestamp properly
                ImGui::Text("--");
                
                ImGui::PopID();
            }
            
            ImGui::EndTable();
        }
        
        ImGui::EndChild();
    }

    void AssetBrowserPanel::RenderContextMenu()
    {
        if (ImGui::BeginPopupContextWindow("AssetContextMenu", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverExistingPopup))
        {
            if (ImGui::MenuItem(ICON_FA_FOLDER_PLUS " New Folder"))
            {
                CreateFolderInCurrentDirectory();
            }
            
            ImGui::Separator();
            
            if (!m_SelectedAssetPaths.empty())
            {
                if (ImGui::MenuItem(ICON_FA_TRASH " Delete", "Del"))
                {
                    DeleteSelectedAssets();
                }
                
                if (m_SelectedAssetPaths.size() == 1)
                {
                    if (ImGui::MenuItem(ICON_FA_PEN_TO_SQUARE " Rename"))
                    {
                        StartRenamingAsset(m_SelectedAssetPaths[0]);
                    }
                    
                    ImGui::Separator();
                    
                    if (ImGui::MenuItem(ICON_FA_COPY " Copy Path"))
                    {
                        ImGui::SetClipboardText(m_SelectedAssetPaths[0].c_str());
                    }
                }
                else
                {
                    ImGui::TextDisabled("%zu assets selected", m_SelectedAssetPaths.size());
                }
            }
            
            ImGui::EndPopup();
        }
    }

    void AssetBrowserPanel::NavigateToDirectory(const std::string& virtualPath)
    {
        m_CurrentDirectory = virtualPath;
        m_NeedsRefresh = true;
        VG_CORE_INFO("Navigated to: {}", m_CurrentDirectory);
    }
    
    void AssetBrowserPanel::BuildFolderHierarchy()
    {
        m_AllFolders.clear();
        std::unordered_set<std::string> uniqueFolders;
        
        // Get the content directory from AssetRegistry
        std::filesystem::path contentDir = m_AssetRegistry->GetContentDirectory();
        
        if (contentDir.empty())
        {
            VG_CORE_WARN("Content directory is empty, cannot build folder hierarchy");
            return;
        }
        
        VG_CORE_INFO("Building folder hierarchy from: {}", contentDir.string());
        
        // Root virtual path is always /content
        std::string rootVirtualPath = "/content";
        uniqueFolders.insert(rootVirtualPath);
        
        // Scan physical directories
        if (std::filesystem::exists(contentDir) && std::filesystem::is_directory(contentDir))
        {
            try
            {
                for (const auto& entry : std::filesystem::recursive_directory_iterator(contentDir))
                {
                    if (entry.is_directory())
                    {
                        // Convert to virtual path
                        std::filesystem::path relativePath = std::filesystem::relative(entry.path(), contentDir);
                        std::string virtualPath = rootVirtualPath + "/" + relativePath.string();
                        
                        // Normalize to forward slashes
                        std::replace(virtualPath.begin(), virtualPath.end(), '\\', '/');
                        
                        uniqueFolders.insert(virtualPath);
                    }
                }
            }
            catch (const std::filesystem::filesystem_error& e)
            {
                VG_CORE_ERROR("Error scanning directories: {}", e.what());
            }
        }
        else
        {
            VG_CORE_WARN("Content directory does not exist: {}", contentDir.string());
        }
        
        m_AllFolders = std::vector<std::string>(uniqueFolders.begin(), uniqueFolders.end());
        std::sort(m_AllFolders.begin(), m_AllFolders.end());
        
        VG_CORE_INFO("Built folder hierarchy: {} folders", m_AllFolders.size());
        for (const auto& folder : m_AllFolders)
        {
            VG_CORE_INFO("  Folder: {}", folder);
        }
    }

    void AssetBrowserPanel::RefreshAssets()
    {
        // Use AssetRegistry's built-in directory filtering with virtual path
        VG_CORE_INFO("AssetBrowserPanel: Refreshing assets for directory: {}", m_CurrentDirectory);
        m_CachedAssets = m_AssetRegistry->GetAssetsInDirectory(m_CurrentDirectory);
        
        VG_INFO("Refreshed assets: {} items in {}", m_CachedAssets.size(), m_CurrentDirectory);
    }

    const char* AssetBrowserPanel::GetIconForAssetType(core::EAssetType type) const
    {
        switch (type)
        {
            case core::EAssetType::Texture:        return ICON_FA_IMAGE;
            case core::EAssetType::StaticMesh:     return ICON_FA_CUBE;
            case core::EAssetType::Audio:          return ICON_FA_VOLUME_HIGH;
            case core::EAssetType::Material:       return ICON_FA_PALETTE;
            case core::EAssetType::Level:          return ICON_FA_MAP;
            case core::EAssetType::Script:         return ICON_FA_FILE_CODE;
            case core::EAssetType::Shader:         return ICON_FA_WAND_MAGIC_SPARKLES;
            case core::EAssetType::Animation:      return ICON_FA_PERSON_RUNNING;
            case core::EAssetType::Prefab:         return ICON_FA_BOX;
            case core::EAssetType::Blueprint:      return ICON_FA_DIAGRAM_PROJECT;
            case core::EAssetType::DataTable:      return ICON_FA_TABLE;
            case core::EAssetType::Config:         return ICON_FA_GEAR;
            default:                               return ICON_FA_FILE;
        }
    }

    ImVec4 AssetBrowserPanel::GetColorForAssetType(core::EAssetType type) const
    {
        switch (type)
        {
            case core::EAssetType::Texture:        return ImVec4(0.4f, 0.6f, 0.9f, 0.4f);  // Blue
            case core::EAssetType::StaticMesh:     return ImVec4(0.9f, 0.5f, 0.3f, 0.4f);  // Orange
            case core::EAssetType::Audio:          return ImVec4(0.3f, 0.9f, 0.5f, 0.4f);  // Green
            case core::EAssetType::Material:       return ImVec4(0.9f, 0.4f, 0.7f, 0.4f);  // Pink
            case core::EAssetType::Level:          return ImVec4(0.7f, 0.3f, 0.9f, 0.4f);  // Purple
            case core::EAssetType::Script:         return ImVec4(0.9f, 0.9f, 0.3f, 0.4f);  // Yellow
            default:                               return ImVec4(0.5f, 0.5f, 0.5f, 0.4f);  // Gray
        }
    }

    std::vector<const core::AssetMetadata*> AssetBrowserPanel::GetFilteredAssets() const
    {
        std::vector<const core::AssetMetadata*> filtered;
        
        for (const auto* asset : m_CachedAssets)
        {
            // Defensive null check - skip invalid pointers
            if (!asset)
            {
                VG_CORE_WARN("GetFilteredAssets: Encountered null asset pointer, skipping");
                continue;
            }
            
            // Type filter
            if (m_FilterType != core::EAssetType::Unknown && asset->Type != m_FilterType)
                continue;
            
            // Search filter
            if (!m_SearchQuery.empty())
            {
                std::string nameLower = asset->Name;
                std::string queryLower = m_SearchQuery;
                
                std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
                std::transform(queryLower.begin(), queryLower.end(), queryLower.begin(), ::tolower);
                
                if (nameLower.find(queryLower) == std::string::npos)
                    continue;
            }
            
            filtered.push_back(asset);
        }
        
        return filtered;
    }

    std::vector<std::string> AssetBrowserPanel::GetSubdirectories(const std::string& virtualPath) const
    {
        std::unordered_set<std::string> uniqueDirs;
        
        // Get all assets and find unique parent directories that are children of current path
        auto allAssets = m_AssetRegistry->GetAllAssets();
        
        for (const auto* asset : allAssets)
        {
            const std::string& assetPath = asset->Id.VirtualPath;
            
            // Check if asset is under current directory
            if (assetPath.find(virtualPath) == 0 && assetPath.length() > virtualPath.length())
            {
                // Get the remaining path after current directory
                std::string remainder = assetPath.substr(virtualPath.length());
                if (!remainder.empty() && remainder[0] == '/')
                    remainder = remainder.substr(1);
                
                // Find first slash - that's a subdirectory
                size_t slashPos = remainder.find('/');
                if (slashPos != std::string::npos)
                {
                    std::string subdir = virtualPath + "/" + remainder.substr(0, slashPos);
                    uniqueDirs.insert(subdir);
                }
            }
        }
        
        return std::vector<std::string>(uniqueDirs.begin(), uniqueDirs.end());
    }
    
    std::vector<std::string> AssetBrowserPanel::GetImmediateSubdirectories(const std::string& virtualPath) const
    {
        std::vector<std::string> subdirs;
        
        for (const auto& folder : m_AllFolders)
        {
            // Check if this folder is a direct child of virtualPath
            if (folder.find(virtualPath) == 0 && folder.length() > virtualPath.length())
            {
                std::string remainder = folder.substr(virtualPath.length());
                if (!remainder.empty() && remainder[0] == '/')
                    remainder = remainder.substr(1);
                
                // If no more slashes, it's a direct child
                if (remainder.find('/') == std::string::npos)
                {
                    subdirs.push_back(folder);
                }
            }
        }
        
        std::sort(subdirs.begin(), subdirs.end());
        return subdirs;
    }

    void AssetBrowserPanel::OnAssetDiscovered(const std::string& path, core::EAssetType type)
    {
        m_NeedsRefresh = true;
        m_NeedsFolderRebuild = true;
    }

    void AssetBrowserPanel::OnAssetRemoved(const std::string& path)
    {
        // Mark that we need to refresh, but don't refresh immediately
        // This prevents race conditions during batch deletions where the cache
        // might contain partially-deleted assets
        m_NeedsRefresh = true;
        m_NeedsFolderRebuild = true;
        
        // Remove from selection if selected (defensive check for empty)
        if (!m_SelectedAssetPaths.empty())
        {
            auto it = std::find(m_SelectedAssetPaths.begin(), m_SelectedAssetPaths.end(), path);
            if (it != m_SelectedAssetPaths.end())
            {
                m_SelectedAssetPaths.erase(it);
            }
        }
        
        if (m_LastClickedAssetPath == path)
        {
            m_LastClickedAssetPath.clear();
        }
    }

    void AssetBrowserPanel::OnAssetModified(const std::string& path)
    {
        // Asset metadata might have changed, refresh
        m_NeedsRefresh = true;
    }
    
    void AssetBrowserPanel::OnAssetRegistryScanned(size_t assetCount)
    {
        VG_CORE_INFO("AssetBrowserPanel: Registry scanned with {} assets, rebuilding folder tree", assetCount);
        m_NeedsRefresh = true;
        m_NeedsFolderRebuild = true;
    }
    
    bool AssetBrowserPanel::IsAssetSelected(const std::string& virtualPath) const
    {
        return std::find(m_SelectedAssetPaths.begin(), m_SelectedAssetPaths.end(), virtualPath) != m_SelectedAssetPaths.end();
    }
    
    void AssetBrowserPanel::ToggleAssetSelection(const std::string& virtualPath, bool ctrlHeld)
    {
        VG_CORE_INFO("ToggleAssetSelection called: path={}, ctrl={}", virtualPath, ctrlHeld);
        
        if (ctrlHeld)
        {
            // Ctrl+Click: Toggle selection
            auto it = std::find(m_SelectedAssetPaths.begin(), m_SelectedAssetPaths.end(), virtualPath);
            if (it != m_SelectedAssetPaths.end())
            {
                m_SelectedAssetPaths.erase(it);
                VG_CORE_INFO("Deselected asset (now {} selected)", m_SelectedAssetPaths.size());
            }
            else
            {
                m_SelectedAssetPaths.push_back(virtualPath);
                VG_CORE_INFO("Added to selection (now {} selected)", m_SelectedAssetPaths.size());
            }
        }
        else
        {
            // Normal click: Select only this asset
            m_SelectedAssetPaths.clear();
            m_SelectedAssetPaths.push_back(virtualPath);
            VG_CORE_INFO("Selected single asset: {}", virtualPath);
        }
        
        m_LastClickedAssetPath = virtualPath;
    }
    
    void AssetBrowserPanel::ClearSelection()
    {
        m_SelectedAssetPaths.clear();
        m_LastClickedAssetPath.clear();
    }
    
    void AssetBrowserPanel::DeleteSelectedAssets()
    {
        if (m_SelectedAssetPaths.empty())
        {
            VG_CORE_WARN("DeleteSelectedAssets called but no assets selected");
            return;
        }
        
        VG_CORE_INFO("Deleting {} selected asset(s)", m_SelectedAssetPaths.size());
        
        // Copy the selection to avoid issues with modification during iteration
        std::vector<std::string> pathsToDelete = m_SelectedAssetPaths;
        
        // CRITICAL: Clear cached assets immediately to prevent dangling pointers during rendering
        // This must happen BEFORE we start unregistering assets from the registry
        m_CachedAssets.clear();
        
        // Clear selection immediately to avoid rendering issues
        ClearSelection();
        
        // Track successful deletions for logging
        int successCount = 0;
        int failCount = 0;
        
        // Process all deletions first, before refreshing
        for (const auto& virtualPath : pathsToDelete)
        {
            // Skip empty paths
            if (virtualPath.empty())
            {
                VG_CORE_WARN("Skipping empty virtual path");
                failCount++;
                continue;
            }
            
            VG_CORE_INFO("Processing deletion for: {}", virtualPath);
            
            // Get absolute path from virtual path
            std::filesystem::path absolutePath = m_AssetRegistry->ToAbsolutePath(virtualPath);
            
            VG_CORE_INFO("Resolved absolute path: {}", absolutePath.string());
            
            if (absolutePath.empty())
            {
                VG_CORE_WARN("Could not resolve absolute path for: {}", virtualPath);
                failCount++;
                continue;
            }
            
            // Delete the file using FileSystem
            if (platform::FileSystem::Get().FileExists(absolutePath))
            {
                VG_CORE_INFO("File exists, attempting to delete: {}", absolutePath.string());
                
                if (platform::FileSystem::Get().RemoveAll(absolutePath))
                {
                    VG_CORE_INFO("Successfully deleted file: {}", absolutePath.string());
                    
                    // Unregister from asset registry
                    // Note: This will trigger OnAssetRemoved event
                    m_AssetRegistry->UnregisterAsset(virtualPath);
                    successCount++;
                }
                else
                {
                    VG_CORE_ERROR("Failed to delete file: {}", absolutePath.string());
                    failCount++;
                }
            }
            else
            {
                VG_CORE_WARN("File does not exist: {}", absolutePath.string());
                failCount++;
            }
        }
        
        // Refresh only once after all deletions to avoid multiple refresh cycles
        // Note: m_NeedsRefresh was already set by OnAssetRemoved events, but we
        // force a refresh here to ensure UI is up to date
        RefreshAssets();
        
        VG_CORE_INFO("Delete operation completed: {} succeeded, {} failed", successCount, failCount);
    }

    void AssetBrowserPanel::StartRenamingAsset(const std::string& virtualPath)
    {
        const auto* asset = m_AssetRegistry->GetAssetByPath(virtualPath);
        if (!asset)
        {
            VG_CORE_WARN("Cannot rename - asset not found: {}", virtualPath);
            return;
        }
        
        m_RenamingAssetPath = virtualPath;
        
        // Copy current name (without extension) to rename buffer
        // Use portable string copy instead of platform-specific strncpy_s
        size_t copyLen = std::min(asset->Name.length(), sizeof(m_RenameBuffer) - 1);
        asset->Name.copy(m_RenameBuffer, copyLen);
        m_RenameBuffer[copyLen] = '\0';
        
        m_RenameJustActivated = true;
        
        VG_CORE_INFO("Started renaming asset: {}", virtualPath);
    }

    void AssetBrowserPanel::ApplyRename()
    {
        if (m_RenamingAssetPath.empty())
            return;
        
        std::string newName = m_RenameBuffer;
        
        // Trim whitespace
        newName.erase(0, newName.find_first_not_of(" \t\r\n"));
        newName.erase(newName.find_last_not_of(" \t\r\n") + 1);
        
        if (newName.empty())
        {
            VG_CORE_WARN("Rename cancelled - empty name");
            CancelRename();
            return;
        }
        
        const auto* asset = m_AssetRegistry->GetAssetByPath(m_RenamingAssetPath);
        if (!asset)
        {
            VG_CORE_ERROR("Asset not found for rename: {}", m_RenamingAssetPath);
            CancelRename();
            return;
        }
        
        // Check if name actually changed
        if (newName == asset->Name)
        {
            VG_CORE_INFO("Name unchanged, cancelling rename");
            CancelRename();
            return;
        }
        
        // Build new path with extension
        std::filesystem::path oldAbsolutePath = asset->AbsolutePath;
        std::filesystem::path newAbsolutePath = oldAbsolutePath.parent_path() / (newName + asset->FileExtension);
        
        // Perform the rename using FileSystem abstraction
        if (!platform::FileSystem::Get().RenameFile(oldAbsolutePath, newAbsolutePath))
        {
            // Error already logged by FileSystem
            CancelRename();
            return;
        }
        
        VG_CORE_INFO("Renamed file: {} -> {}", oldAbsolutePath.string(), newAbsolutePath.string());
        
        // Unregister old path
        m_AssetRegistry->UnregisterAsset(m_RenamingAssetPath);
        
        // Register new path
        m_AssetRegistry->RegisterAsset(newAbsolutePath);
        
        // Update selection to new path
        std::string newVirtualPath = m_AssetRegistry->ToVirtualPath(newAbsolutePath);
        auto it = std::find(m_SelectedAssetPaths.begin(), m_SelectedAssetPaths.end(), m_RenamingAssetPath);
        if (it != m_SelectedAssetPaths.end())
        {
            *it = newVirtualPath;
        }
        
        VG_CORE_INFO("Rename completed successfully");
        
        CancelRename();
        RefreshAssets();
    }

    void AssetBrowserPanel::CancelRename()
    {
        m_RenamingAssetPath.clear();
        m_RenameBuffer[0] = '\0';
        m_RenameJustActivated = false;
    }

    void AssetBrowserPanel::ImportFilesToCurrentDirectory()
    {
        // Get the content directory
        std::filesystem::path contentDir = m_AssetRegistry->GetContentDirectory();
        if (contentDir.empty())
        {
            VG_CORE_ERROR("Content directory not available, cannot import files");
            return;
        }

        // Calculate the destination directory based on current navigation
        std::filesystem::path destDir = contentDir;
        
        if (m_CurrentDirectory != "/content")
        {
            std::string subPath = m_CurrentDirectory;
            // Remove "/content" prefix
            if (subPath.find("/content") == 0)
            {
                subPath = subPath.substr(8); // Remove "/content"
            }
            // Replace forward slashes with backslashes for Windows paths
            std::replace(subPath.begin(), subPath.end(), '/', '\\');
            
            // Remove leading separator if present
            if (!subPath.empty() && (subPath[0] == '\\' || subPath[0] == '/'))
            {
                subPath = subPath.substr(1);
            }
            
            if (!subPath.empty())
            {
                destDir = destDir / subPath;
            }
        }

        // Open file picker dialog (platform-agnostic)
        auto selectedFiles = platform::FileSystem::Get().OpenFileDialog(
            "Import Files to Project",
            "",  // Empty filter = show all files
            true  // Allow multiple selection
        );

        if (selectedFiles.empty())
        {
            VG_CORE_INFO("File import cancelled by user");
            return;
        }

        VG_CORE_INFO("Importing {} file(s) to: {}", selectedFiles.size(), destDir.string());

        // Create destination directory if it doesn't exist
        if (!std::filesystem::exists(destDir))
        {
            std::filesystem::create_directories(destDir);
            VG_CORE_INFO("Created directory: {}", destDir.string());
        }

        int successCount = 0;
        int failCount = 0;

        for (const auto& sourcePath : selectedFiles)
        {
            try
            {
                // Validate source file
                if (!std::filesystem::exists(sourcePath))
                {
                    VG_CORE_ERROR("Source file does not exist: {}", sourcePath.string());
                    failCount++;
                    continue;
                }

                if (!std::filesystem::is_regular_file(sourcePath))
                {
                    VG_CORE_WARN("Path is not a regular file, skipping: {}", sourcePath.string());
                    failCount++;
                    continue;
                }

                // Build destination path
                std::filesystem::path destPath = destDir / sourcePath.filename();

                // Check if file already exists
                if (std::filesystem::exists(destPath))
                {
                    VG_CORE_WARN("File already exists, skipping: {}", destPath.string());
                    failCount++;
                    continue;
                }

                // Copy the file
                std::filesystem::copy_file(sourcePath, destPath, std::filesystem::copy_options::none);
                VG_CORE_INFO("Imported: {} -> {}", sourcePath.string(), destPath.string());
                successCount++;
            }
            catch (const std::filesystem::filesystem_error& e)
            {
                VG_CORE_ERROR("Filesystem error importing '{}': {}", sourcePath.string(), e.what());
                failCount++;
            }
            catch (const std::exception& e)
            {
                VG_CORE_ERROR("Error importing '{}': {}", sourcePath.string(), e.what());
                failCount++;
            }
        }

        if (successCount > 0)
        {
            VG_CORE_INFO("Successfully imported {}/{} file(s)", successCount, selectedFiles.size());
            // Trigger asset registry scan to pick up new files
            m_AssetRegistry->ScanContentDirectory(false);
        }
        else
        {
            VG_CORE_WARN("No files were imported");
        }
    }

    void AssetBrowserPanel::CreateFolderInCurrentDirectory()
    {
        CreateFolderInDirectory(m_CurrentDirectory);
    }

    void AssetBrowserPanel::CreateFolderInDirectory(const std::string& virtualPath)
    {
        // Get the content directory
        std::filesystem::path contentDir = m_AssetRegistry->GetContentDirectory();
        if (contentDir.empty())
        {
            VG_CORE_ERROR("Content directory not available, cannot create folder");
            return;
        }

        // Convert virtual path to absolute path
        std::filesystem::path absolutePath = m_AssetRegistry->ToAbsolutePath(virtualPath);
        
        if (absolutePath.empty())
        {
            VG_CORE_ERROR("Could not resolve absolute path for: {}", virtualPath);
            return;
        }

        // Validate that the target directory exists
        if (!platform::FileSystem::Get().DirectoryExists(absolutePath))
        {
            VG_CORE_ERROR("Target directory does not exist: {}", absolutePath.string());
            return;
        }

        // Create the new folder using FileSystem
        std::filesystem::path newFolderPath = platform::FileSystem::Get().CreateFolder(absolutePath, "NewFolder");
        
        if (newFolderPath.empty())
        {
            VG_CORE_ERROR("Failed to create folder in: {}", absolutePath.string());
            return;
        }

        VG_CORE_INFO("Created new folder: {}", newFolderPath.string());
        
        // Trigger folder hierarchy rebuild to show the new folder
        m_NeedsFolderRebuild = true;
        
        // Convert the new folder's absolute path to virtual path
        std::string newFolderVirtualPath = m_AssetRegistry->ToVirtualPath(newFolderPath);
        
        // Automatically start renaming the new folder
        // We'll do this on the next frame after the folder hierarchy is rebuilt
        // For now, just store the path and we'll trigger rename after rebuild
        StartRenamingFolder(newFolderVirtualPath);
    }

    void AssetBrowserPanel::DeleteFolder(const std::string& virtualPath)
    {
        // Safety check: never delete root content folder
        if (virtualPath == "/content")
        {
            VG_CORE_WARN("Cannot delete root content folder");
            return;
        }

        // Get absolute path using AssetRegistry helper
        std::filesystem::path fullPath = m_AssetRegistry->ToAbsolutePath(virtualPath);
        
        if (fullPath.empty())
        {
            VG_CORE_ERROR("Invalid virtual path for deletion: {}", virtualPath);
            return;
        }

        // Additional safety check to ensure we are strictly under content directory
        std::filesystem::path contentDir = m_AssetRegistry->GetContentDirectory();
        std::filesystem::path canonicalContent = std::filesystem::weakly_canonical(contentDir);
        std::filesystem::path canonicalTarget = std::filesystem::weakly_canonical(fullPath);
        
        // Check if target is actually inside content dir
        // path string comparison or helper
        std::string contentPathStr = canonicalContent.string();
        std::string targetPathStr = canonicalTarget.string();
        
        if (targetPathStr.find(contentPathStr) != 0 || targetPathStr == contentPathStr)
        {
             VG_CORE_ERROR("Security check failed: Cannot delete folders outside content directory: {}", fullPath.string());
             return;
        }
        
        VG_CORE_INFO("Deleting folder: {} -> {}", virtualPath, fullPath.string());
        
        if (platform::FileSystem::Get().RemoveAll(fullPath))
        {
            VG_CORE_INFO("Folder deleted successfully");
            
            // Navigate to parent if we were inside the deleted folder or any of its subfolders
            // If current directory starts with the deleted folder path
            if (m_CurrentDirectory.find(virtualPath) == 0)
            {
                // Navigate to parent of deleted folder
                size_t lastSlash = virtualPath.find_last_of('/');
                std::string parentPath = virtualPath.substr(0, lastSlash);
                if (parentPath.empty()) parentPath = "/content"; // Should be /content if deleting a top level folder
                NavigateToDirectory(parentPath);
            }
            
            // Force refresh of asset registry and UI
            m_AssetRegistry->ScanContentDirectory(true);
            m_NeedsRefresh = true;
            m_NeedsFolderRebuild = true;
        }
        else
        {
            VG_CORE_ERROR("Failed to delete folder: {}", fullPath.string());
        }
    }

    void AssetBrowserPanel::StartRenamingFolder(const std::string& virtualPath)
    {
        // Convert virtual path to absolute path to get the folder name
        std::filesystem::path absolutePath = m_AssetRegistry->ToAbsolutePath(virtualPath);
        
        if (absolutePath.empty())
        {
            VG_CORE_WARN("Cannot rename - could not resolve path: {}", virtualPath);
            return;
        }
        
        m_RenamingFolderPath = virtualPath;
        
        // Get the folder name (last component of the path)
        std::string folderName = absolutePath.filename().string();
        
        // Copy folder name to rename buffer
        size_t copyLen = std::min(folderName.length(), sizeof(m_FolderRenameBuffer) - 1);
        folderName.copy(m_FolderRenameBuffer, copyLen);
        m_FolderRenameBuffer[copyLen] = '\0';
        
        m_FolderRenameJustActivated = true;
        
        VG_CORE_INFO("Started renaming folder: {}", virtualPath);
    }

    void AssetBrowserPanel::ApplyFolderRename()
    {
        if (m_RenamingFolderPath.empty())
            return;
        
        std::string newName = m_FolderRenameBuffer;
        
        // Trim whitespace
        newName.erase(0, newName.find_first_not_of(" \t\r\n"));
        newName.erase(newName.find_last_not_of(" \t\r\n") + 1);
        
        if (newName.empty())
        {
            VG_CORE_WARN("Folder rename cancelled - empty name");
            CancelFolderRename();
            return;
        }
        
        // Get the old absolute path
        std::filesystem::path oldAbsolutePath = m_AssetRegistry->ToAbsolutePath(m_RenamingFolderPath);
        
        if (oldAbsolutePath.empty())
        {
            VG_CORE_ERROR("Folder not found for rename: {}", m_RenamingFolderPath);
            CancelFolderRename();
            return;
        }
        
        // Check if name actually changed
        std::string currentName = oldAbsolutePath.filename().string();
        if (newName == currentName)
        {
            VG_CORE_INFO("Folder name unchanged, cancelling rename");
            CancelFolderRename();
            return;
        }
        
        // Build new path
        std::filesystem::path newAbsolutePath = oldAbsolutePath.parent_path() / newName;
        
        // Check if target already exists
        if (platform::FileSystem::Get().DirectoryExists(newAbsolutePath))
        {
            VG_CORE_ERROR("Cannot rename - folder already exists: {}", newAbsolutePath.string());
            CancelFolderRename();
            return;
        }
        
        // Perform the rename using FileSystem abstraction
        if (!platform::FileSystem::Get().RenameFile(oldAbsolutePath, newAbsolutePath))
        {
            // Error already logged by FileSystem
            CancelFolderRename();
            return;
        }
        
        VG_CORE_INFO("Renamed folder: {} -> {}", oldAbsolutePath.string(), newAbsolutePath.string());
        
        // Update current directory if we renamed it
        std::string newVirtualPath = m_AssetRegistry->ToVirtualPath(newAbsolutePath);
        if (m_CurrentDirectory == m_RenamingFolderPath)
        {
            m_CurrentDirectory = newVirtualPath;
        }
        
        // Trigger folder hierarchy rebuild to reflect the change
        m_NeedsFolderRebuild = true;
        m_NeedsRefresh = true;
        
        VG_CORE_INFO("Folder rename completed successfully");
        
        CancelFolderRename();
    }

    void AssetBrowserPanel::CancelFolderRename()
    {
        m_RenamingFolderPath.clear();
        m_FolderRenameBuffer[0] = '\0';
        m_FolderRenameJustActivated = false;
    }

} // namespace Vanguard::editor
