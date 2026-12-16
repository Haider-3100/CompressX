// shellapi.h has to come before "using namespace std", because Windows has
// its own "byte" and it would clash with std::byte
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "Screens.h"

#include <cstdio>
#include <filesystem>

#include "imgui.h"
#include "imgui_stdlib.h"

namespace fs = std::filesystem;

static const ImVec4 GREEN(0.45f, 0.83f, 0.60f, 1.0f);
static const ImVec4 RED(1.00f, 0.50f, 0.46f, 1.0f);
static const ImVec4 YELLOW(0.96f, 0.78f, 0.42f, 1.0f);

void setupStyle(float scale) {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = 18.0f;
    style.WindowPadding = ImVec2(18, 14);
    style.FramePadding = ImVec2(10, 6);
    style.ItemSpacing = ImVec2(10, 9);
    style.CellPadding = ImVec2(8, 4);
    style.FrameRounding = 5;
    style.PopupRounding = 6;
    style.TabRounding = 5;
    style.ChildRounding = 5;
    style.WindowBorderSize = 0;

    ImVec4* colors = style.Colors;
    const ImVec4 accent(0.16f, 0.47f, 0.50f, 1), accentLight(0.21f, 0.58f, 0.61f, 1);
    colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.12f, 0.14f, 1);
    colors[ImGuiCol_PopupBg] = ImVec4(0.14f, 0.16f, 0.19f, 1);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.17f, 0.20f, 0.23f, 1);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, 0.55f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.17f, 0.20f, 0.23f, 1);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.21f, 0.25f, 0.29f, 1);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.24f, 0.29f, 0.33f, 1);
    colors[ImGuiCol_Button] = ImVec4(0.22f, 0.26f, 0.30f, 1);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.33f, 0.38f, 1);
    colors[ImGuiCol_ButtonActive] = accent;
    colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.18f, 0.21f, 1);
    colors[ImGuiCol_TabHovered] = accentLight;
    colors[ImGuiCol_TabSelected] = accent;
    colors[ImGuiCol_Header] = accent;
    colors[ImGuiCol_HeaderHovered] = accentLight;
    colors[ImGuiCol_HeaderActive] = accentLight;
    colors[ImGuiCol_CheckMark] = ImVec4(0.45f, 0.85f, 0.86f, 1);
    colors[ImGuiCol_PlotHistogram] = accentLight;  // the progress bar
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.16f, 0.19f, 0.22f, 1);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(1, 1, 1, 0.025f);

    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;

    // The normal Windows font. If it is missing, ImGui uses its own.
    const char* fontFile = "C:\\Windows\\Fonts\\segoeui.ttf";
    if (fs::exists(fontFile)) {
        ImGui::GetIO().Fonts->AddFontFromFileTTF(fontFile);
        // Letters Segoe UI does not have (Japanese, Chinese) come from here
        const char* extraFont = "C:\\Windows\\Fonts\\YuGothM.ttc";
        if (fs::exists(extraFont)) {
            ImFontConfig config;
            config.MergeMode = true;
            ImGui::GetIO().Fonts->AddFontFromFileTTF(extraFont, 0, &config);
        }
    }
}

// ---------- Small helpers ----------

// 1536 -> "1.5 KB"
static string sizeText(uint64_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = double(bytes);
    int unit = 0;
    while (value >= 1024 && unit < 4) {
        value /= 1024;
        unit++;
    }
    char text[32];
    snprintf(text, sizeof(text), unit == 0 ? "%.0f %s" : "%.1f %s", value, units[unit]);
    return text;
}

static string savedText(uint64_t original, uint64_t compressed) {
    double saved = original == 0 ? 0 : 100.0 * (1.0 - double(compressed) / original);
    char text[32];
    snprintf(text, sizeof(text), "%.1f%%", saved);
    return text;
}

static string ratioText(uint64_t original, uint64_t compressed) {
    if (compressed == 0) {
        return "-";
    }
    char text[32];
    snprintf(text, sizeof(text), "%.2f:1", double(original) / compressed);
    return text;
}

static string timeText(double milliseconds) {
    if (milliseconds < 0) {
        return "-";  // not measured
    }
    char text[32];
    snprintf(text, sizeof(text), "%.2f ms", milliseconds);
    return text;
}

static void cell(const string& text) {
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(text.c_str());
}

// Text that starts a new line when it reaches the edge of the window
static void wrapped(const string& text) {
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

static void coloredText(const ImVec4& color, const string& text) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    wrapped(text);
    ImGui::PopStyleColor();
}

// The one important button of a tab
static bool mainButton(const char* label) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.47f, 0.50f, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.21f, 0.58f, 0.61f, 1));
    bool clicked = ImGui::Button(label);
    ImGui::PopStyleColor(2);
    return clicked;
}

// A label and a text box that leaves 'spaceRight' free for a button.
// Returns true when Enter is pressed.
static bool pathBox(const char* id, const char* hint, string& text, float spaceRight) {
    ImGui::SetNextItemWidth(-spaceRight);
    return ImGui::InputTextWithHint(id, hint, &text, ImGuiInputTextFlags_EnterReturnsTrue);
}

static float buttonWidth(const char* label) {
    return ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2 +
           ImGui::GetStyle().ItemSpacing.x;
}

// Opens File Explorer. With 'select' it opens the folder around the file.
static void showInExplorer(const string& path, bool select) {
    wstring arguments = L"\"" + fs::path(path).wstring() + L"\"";
    if (select) {
        arguments = L"/select," + arguments;
    }
    ShellExecuteW(nullptr, nullptr, L"explorer.exe", arguments.c_str(), nullptr,
                  SW_SHOWNORMAL);
}

const ImGuiTableFlags TABLE_STYLE = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersOuter |
                                    ImGuiTableFlags_BordersInnerH |
                                    ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;

// ---------- Progress and results ----------

static void drawProgress(App& app) {
    JobProgress progress = app.jobs.progress();
    if (progress.total > 1) {
        string text = to_string(progress.done) + " of " + to_string(progress.total);
        ImGui::ProgressBar(float(progress.done) / progress.total,
                           ImVec2(-buttonWidth("Cancel"), 0), text.c_str());
    } else {
        // Only one file: we cannot know how far it is, so just show movement
        ImGui::ProgressBar(-1.0f * float(ImGui::GetTime()),
                           ImVec2(-buttonWidth("Cancel"), 0), "Working...");
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(app.jobs.cancelling());
    if (ImGui::Button("Cancel")) {
        app.jobs.cancel();
    }
    ImGui::EndDisabled();
    if (app.jobs.cancelling()) {
        ImGui::TextDisabled("Stopping after the current file...");
    } else {
        ImGui::TextDisabled("%s", progress.name.c_str());
    }
}

static void drawError(App& app) {
    if (!app.error.empty()) {
        coloredText(RED, app.error);
    }
}

static void statsRow(const string& name, uint64_t original, uint64_t compressed,
                     double compressMs, double decompressMs, const string& method) {
    ImGui::TableNextRow();
    cell(name);
    cell(sizeText(original));
    cell(sizeText(compressed));
    cell(savedText(original, compressed));
    cell(ratioText(original, compressed));
    cell(timeText(compressMs));
    cell(timeText(decompressMs));
    cell(method);
}

// The statistics table: a total row first, then one row for every file
static void drawStats(const vector<FileStats>& stats) {
    if (stats.empty() || !ImGui::BeginTable("stats", 8, TABLE_STYLE, ImVec2(0, -1))) {
        return;
    }
    ImGui::TableSetupScrollFreeze(0, 1);  // keep the titles visible
    ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthStretch, 3.2f);
    for (const char* title : {"Original", "Compressed", "Saved", "Ratio", "Compress",
                              "Decompress", "Method"}) {
        ImGui::TableSetupColumn(title, ImGuiTableColumnFlags_WidthStretch, 1.2f);
    }
    ImGui::TableHeadersRow();

    uint64_t original = 0, compressed = 0;
    double compressMs = 0, decompressMs = 0;
    bool timedCompress = true, timedDecompress = true;
    for (const FileStats& file : stats) {
        original += file.originalSize;
        compressed += file.compressedSize;
        compressMs += file.compressMs;
        decompressMs += file.decompressMs;
        timedCompress = timedCompress && file.compressMs >= 0;
        timedDecompress = timedDecompress && file.decompressMs >= 0;
    }
    if (stats.size() > 1) {
        ImGui::PushStyleColor(ImGuiCol_Text, YELLOW);
        statsRow("Total (" + to_string(stats.size()) + " files)", original, compressed,
                 timedCompress ? compressMs : -1, timedDecompress ? decompressMs : -1, "");
        ImGui::PopStyleColor();
    }

    // The clipper only draws the rows you can see, so long lists stay fast
    ImGuiListClipper clipper;
    clipper.Begin(int(stats.size()));
    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
            const FileStats& file = stats[i];
            statsRow(file.name, file.originalSize, file.compressedSize, file.compressMs,
                     file.decompressMs, Compressor::name(file.algorithm));
        }
    }
    ImGui::EndTable();
}

static void drawResult(const JobResult& result, const string& title, const string& place,
                       bool isFile) {
    ImGui::SeparatorText(title.c_str());
    coloredText(result.ok ? GREEN : RED, result.messages);
    if (result.ok && ImGui::Button(isFile ? "Show in folder" : "Open folder")) {
        showInExplorer(place, isFile);
    }
    drawStats(result.stats);
}

// ---------- Compress tab ----------

static void drawItems(App& app) {
    float height = ImGui::GetTextLineHeightWithSpacing() * 6.5f;
    if (app.items.empty()) {
        ImGui::BeginChild("empty", ImVec2(0, height), ImGuiChildFlags_Borders);
        const char* text = "Drop files or folders here, or use the buttons above";
        ImVec2 size = ImGui::CalcTextSize(text), space = ImGui::GetContentRegionAvail();
        ImGui::SetCursorPos(ImVec2((ImGui::GetWindowWidth() - size.x) / 2,
                                   ImGui::GetCursorPosY() + (space.y - size.y) / 2));
        ImGui::TextDisabled("%s", text);
        ImGui::EndChild();
        return;
    }

    int removeThis = -1;
    if (ImGui::BeginTable("items", 2, TABLE_STYLE, ImVec2(0, height))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        string title = "Selected (" + to_string(app.items.size()) + ")###path";
        ImGui::TableSetupColumn(title.c_str(), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("##remove", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableHeadersRow();
        for (int i = 0; i < int(app.items.size()); i++) {
            ImGui::PushID(i);
            ImGui::TableNextRow();
            cell(app.items[i]);
            ImGui::TableNextColumn();
            if (ImGui::SmallButton("Remove")) {
                removeThis = i;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (removeThis >= 0) {  // not inside the loop, that would skip a row
        app.removeItem(removeThis);
    }
}

static void drawCompressTab(App& app) {
    ImGui::BeginDisabled(app.jobs.busy());

    if (ImGui::Button("Add files...")) {
        app.dialog = Dialog::AddFiles;
    }
    ImGui::SameLine();
    if (ImGui::Button("Add folder...")) {
        app.dialog = Dialog::AddFolder;
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear list")) {
        while (!app.items.empty()) {
            app.removeItem(app.items.size() - 1);
        }
    }
    ImGui::SameLine();
    bool add = pathBox("##typed", "or type / paste a path", app.typedPath, buttonWidth("Add"));
    ImGui::SameLine();
    add = ImGui::Button("Add") || add;
    if (add) {
        app.addItem(app.typedPath);
        if (app.error.empty()) {
            app.typedPath.clear();
        }
    }

    drawItems(app);

    // Method and level
    static const char* explain[] = {
        "auto - try them all, keep the smallest", "store - no compression",
        "rle - repeated bytes",                   "huffman - short codes for common bytes",
        "lz77 - repeated pieces",                 "hybrid - lz77, then huffman"};
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Method");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18);
    ImGui::Combo("##method", &app.method, explain, int(App::METHODS.size()));
    ImGui::SameLine(0, ImGui::GetFontSize() * 1.5f);
    const string& method = App::METHODS[app.method];
    bool usesLevel = method == "auto" || method == "lz77" || method == "hybrid";
    ImGui::BeginDisabled(!usesLevel);  // the other methods ignore the level
    ImGui::TextUnformatted("Level");
    ImGui::SameLine();
    ImGui::RadioButton("1 fast", &app.level, 1);
    ImGui::SameLine();
    ImGui::RadioButton("2 normal", &app.level, 2);
    ImGui::SameLine();
    ImGui::RadioButton("3 best", &app.level, 3);
    ImGui::EndDisabled();

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Save as");
    ImGui::SameLine();
    pathBox("##output", "archive.cx", app.outputArchive, buttonWidth("Browse..."));
    ImGui::SameLine();
    if (ImGui::Button("Browse...")) {
        app.dialog = Dialog::SaveArchive;
    }

    ImGui::EndDisabled();

    // While it works, the progress bar takes the place of the button
    if (app.jobs.busy()) {
        drawProgress(app);
    } else if (mainButton("Compress")) {
        app.clickCompress();
    }
    drawError(app);

    if (app.hasCompressResult) {
        drawResult(app.compressResult, app.compressResult.ok ? "Done" : "Not finished",
                   app.compressedTo, true);
    }
}

// ---------- Extract tab ----------

static void drawEntries(App& app) {
    // Leave room for the results below, once there are any
    float lines = app.hasExtractResult ? 8.0f : 14.0f;
    if (!ImGui::BeginTable("entries", 6, TABLE_STYLE,
                           ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * lines))) {
        return;
    }
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Path in the archive", ImGuiTableColumnFlags_WidthStretch, 4.0f);
    for (const char* title : {"Original", "Compressed", "Saved", "Method", "CRC32 check"}) {
        ImGui::TableSetupColumn(title, ImGuiTableColumnFlags_WidthStretch, 1.1f);
    }
    ImGui::TableHeadersRow();

    ImGuiListClipper clipper;
    clipper.Begin(int(app.entries.size()));
    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
            const ArchiveEntry& entry = app.entries[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::PushID(i);
            bool ticked = app.picked[i] != 0;
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 1));
            if (ImGui::Checkbox("##pick", &ticked)) {
                app.picked[i] = ticked;
            }
            ImGui::PopStyleVar();
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::TextUnformatted((entry.path + (entry.isFolder ? "/" : "")).c_str());
            if (entry.isFolder) {
                cell("-");
                cell("-");
                cell("-");
                cell("folder");
                cell("-");
                continue;
            }
            cell(sizeText(entry.originalSize));
            cell(sizeText(entry.compressedSize));
            cell(savedText(entry.originalSize, entry.compressedSize));
            cell(Compressor::name(entry.algorithm));
            ImGui::TableNextColumn();
            const ImVec4& color = entry.check == "ok" ? GREEN
                                : entry.check == "BAD" ? RED : YELLOW;
            ImGui::TextColored(color, "%s", entry.check.c_str());
        }
    }
    ImGui::EndTable();
}

static void drawExtractTab(App& app) {
    ImGui::BeginDisabled(app.jobs.busy());

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Archive");
    ImGui::SameLine(ImGui::GetFontSize() * 5.5f);
    bool open = pathBox("##archive", "drop a .cx file here, or type / paste its path",
                        app.archivePath, buttonWidth("Browse...") + buttonWidth("Open"));
    ImGui::SameLine();
    if (ImGui::Button("Browse...##archive")) {
        app.dialog = Dialog::OpenArchive;
    }
    ImGui::SameLine();
    open = ImGui::Button("Open") || open;
    if (open) {
        app.openArchive(app.archivePath);
    }

    // Only show the contents if they belong to the archive in the box
    bool listed = !app.listedArchive.empty() && app.listedArchive == app.archivePath;
    if (listed) {
        int files = 0, bad = 0;
        for (const ArchiveEntry& entry : app.entries) {
            files += entry.isFolder ? 0 : 1;
            bad += entry.check == "BAD" ? 1 : 0;
        }
        ImGui::Text("%d files, %d folders", files, int(app.entries.size()) - files);
        if (bad > 0) {
            ImGui::SameLine();
            ImGui::TextColored(RED, "%d damaged (they will not be extracted)", bad);
        }
        drawEntries(app);
    }

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Extract to");
    ImGui::SameLine(ImGui::GetFontSize() * 5.5f);
    pathBox("##folder", "output folder", app.outputFolder, buttonWidth("Browse..."));
    ImGui::SameLine();
    if (ImGui::Button("Browse...##folder")) {
        app.dialog = Dialog::OutputFolder;
    }

    ImGui::EndDisabled();

    if (app.jobs.busy()) {
        drawProgress(app);
    } else {
        if (mainButton("Extract all")) {
            app.clickExtract(false);
        }
        if (listed) {
            ImGui::SameLine();
            if (ImGui::Button("Extract ticked")) {
                app.clickExtract(true);
            }
        }
    }
    drawError(app);

    if (app.hasExtractResult) {
        drawResult(app.extractResult, app.extractResult.ok ? "Done" : "Not finished",
                   app.extractedTo, false);
    }
}

// ---------- The whole window ----------

static void drawQuestion(App& app) {
    if (!app.question.empty() && !ImGui::IsPopupOpen("Are you sure?")) {
        ImGui::OpenPopup("Are you sure?");
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("Are you sure?", nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }
    ImGui::TextUnformatted(app.question.c_str());
    bool yes = mainButton("Replace");
    ImGui::SameLine();
    bool no = ImGui::Button("Go back") || ImGui::IsKeyPressed(ImGuiKey_Escape);
    if (yes || no) {
        function<void()> action = app.onYes;
        app.question.clear();
        app.onYes = nullptr;
        ImGui::CloseCurrentPopup();
        if (yes) {
            action();
        }
    }
    ImGui::EndPopup();
}

void drawApp(App& app) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::Begin("CompressX", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);


    if (ImGui::BeginTabBar("tabs")) {
        Tab wanted = app.switchTo;
        app.switchTo = Tab::None;
        auto flag = [wanted](Tab tab) {
            return wanted == tab ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        };
        if (ImGui::BeginTabItem("  Compress  ", nullptr, flag(Tab::Compress))) {
            drawCompressTab(app);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("  Extract  ", nullptr, flag(Tab::Extract))) {
            drawExtractTab(app);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    drawQuestion(app);
    ImGui::End();
}
