#include "PluginEditor.h"
#include "UiBridge.h"
#include "LexyUi.h"

namespace
{
juce::String mimeFor (const juce::String& path)
{
    const auto ext = path.fromLastOccurrenceOf (".", false, false).toLowerCase();
    if (ext == "html") return "text/html";
    if (ext == "js") return "text/javascript";
    if (ext == "css") return "text/css";
    if (ext == "svg") return "image/svg+xml";
    if (ext == "woff2") return "font/woff2";
    if (ext == "woff") return "font/woff";
    if (ext == "png") return "image/png";
    if (ext == "json") return "application/json";
    return "application/octet-stream";
}

// Set LEXY_UI_URL (e.g. http://localhost:5173) to load the UI from the Vite dev server.
juce::String devServer()
{
    return juce::SystemStats::getEnvironmentVariable ("LEXY_UI_URL", {});
}
} // namespace

LexyEditor::LexyEditor (LexyProcessor& p)
    : AudioProcessorEditor (p),
      lexy (p),
      ui (std::make_unique<juce::ZipFile> (std::make_unique<juce::MemoryInputStream> (LexyUi::ui_zip, LexyUi::ui_zipSize, false))),
      browser (makeOptions())
{
    addAndMakeVisible (browser);
    const auto dev = devServer();
    browser.goToURL (dev.isNotEmpty() ? dev : juce::WebBrowserComponent::getResourceProviderRoot());
    setSize (1040, 600);
}

juce::WebBrowserComponent::Options LexyEditor::makeOptions()
{
    auto provider = [this] (const juce::String& url) -> std::optional<juce::WebBrowserComponent::Resource>
    {
        auto path = url.upToFirstOccurrenceOf ("?", false, false).trimCharactersAtStart ("/");
        if (path.isEmpty())
            path = "index.html";
        const auto* entry = ui->getEntry (path);
        if (entry == nullptr)
            return std::nullopt;
        std::unique_ptr<juce::InputStream> stream (ui->createStreamForEntry (*entry));
        if (stream == nullptr)
            return std::nullopt;
        juce::MemoryBlock block;
        stream->readIntoMemoryBlock (block);
        const auto* bytes = static_cast<const std::byte*> (block.getData());
        return juce::WebBrowserComponent::Resource { std::vector<std::byte> (bytes, bytes + block.getSize()), mimeFor (path) };
    };

    const auto dev = devServer();
    return juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::defaultBackend)
        .withNativeIntegrationEnabled()
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withResourceProvider (provider, dev.isNotEmpty() ? std::optional<juce::String> (dev) : std::nullopt)
        .withNativeFunction ("getModel", [] (const juce::Array<juce::var>&, auto complete) { complete (UiBridge::model()); })
        .withNativeFunction ("getState", [this] (const juce::Array<juce::var>&, auto complete) { complete (UiBridge::state (lexy)); })
        .withNativeFunction ("act", [this] (const juce::Array<juce::var>& args, auto complete)
                            {
                                if (args.isEmpty())
                                    return complete (false);
                                const auto action = args[0].toString();
                                if (action == "chooseCard")
                                {
                                    chooseCard();
                                    return complete (true);
                                }
                                if (action == "importKit" || action == "importPattern")
                                {
                                    chooseImport (action == "importKit");
                                    return complete (true);
                                }
                                if (action == "resetKit")
                                {
                                    lexy.setCardFolder ({});
                                    return complete (true);
                                }
                                juce::Array<juce::var> rest;
                                for (int i = 1; i < args.size(); ++i)
                                    rest.add (args[i]);
                                complete (UiBridge::act (lexy, action, rest));
                            });
}

void LexyEditor::chooseCard()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a copy of the LXR SD card, or one project folder", lexy.getCardFolder());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto folder = fc.getResult();
                              if (folder.isDirectory() && ! lexy.setCardFolder (folder))
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Not an LXR card",
                                                                          folder.getFileName() + " has no project in it. Pick the card's top folder "
                                                                          "(the one with PROJ00) or one project folder (the one with GLO.CFG and the "
                                                                          ".SND and .PAT files).");
                          });
}

void LexyEditor::chooseImport (bool kit)
{
    const auto start = lexy.getCardFolder() == juce::File() ? juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                                            : lexy.getCardFolder();
    chooser = std::make_unique<juce::FileChooser> (kit ? "Import a kit (.snd) into the current kit" : "Import a pattern (.pat) into the active pattern",
                                                   start, kit ? "*.snd" : "*.pat");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, kit] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (! file.existsAsFile())
                                  return;
                              if (! (kit ? lexy.importKit (file) : lexy.importPattern (file)))
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Couldn't import",
                                                                          file.getFileName() + (kit ? " isn't a kit file the LXR can read." : " isn't a pattern file the LXR can read."));
                          });
}

void LexyEditor::resized()
{
    browser.setBounds (getLocalBounds());
}
