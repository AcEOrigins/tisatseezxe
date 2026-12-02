#ifdef WORKBENCH
// Workbench discovers NetApiHandler subclasses by class name (APIFunc).
class TeamHubRequest : JsonApiStruct
{
    string command;
    string resource;
    ref array<string> resources = {};
    void TeamHubRequest()
    {
        RegV("command"); RegV("resource"); RegV("resources");
    }
}

class TeamHubResponse : JsonApiStruct
{
    bool ok = true;
    string error;
    bool connected = true;
    string project;
    ref array<string> loadedProjectRoots = {};
    string activeWorkbenchFile;
    ref array<string> openFiles = {};
    ref array<string> dirtyFiles = {};
    ref array<string> selectedPrefabs = {};
    // Public Workbench APIs do not expose a complete all-module unsaved-document query.
    // Unknown MUST remain false; the desktop blocks live sync in this state.
    bool dirtyStateKnown = false;
    void TeamHubResponse()
    {
        RegV("ok"); RegV("error"); RegV("connected"); RegV("project"); RegV("loadedProjectRoots");
        RegV("activeWorkbenchFile"); RegV("openFiles"); RegV("dirtyFiles");
        RegV("selectedPrefabs"); RegV("dirtyStateKnown");
    }
}

class TeamHubNetApi : NetApiHandler
{
    override JsonApiStruct GetRequest() { return new TeamHubRequest(); }

    override JsonApiStruct GetResponse(JsonApiStruct request)
    {
        TeamHubRequest req = TeamHubRequest.Cast(request);
        TeamHubResponse response = new TeamHubResponse();
        response.project = Workbench.GetCurrentGameProjectFile();
        array<string> loadedAddons = {};
        GameProject.GetLoadedAddons(loadedAddons);
        foreach (string addonGUID : loadedAddons)
        {
            string addonRoot;
            string addonID = GameProject.GetAddonID(addonGUID);
            if (addonID != string.Empty && Workbench.GetAbsolutePath("$" + addonID + ":", addonRoot))
                response.loadedProjectRoots.Insert(addonRoot);
        }
        if (req.command == "GetEditorState")
        {
            WorldEditor editor = Workbench.GetModule(WorldEditor);
            if (editor)
            {
                WorldEditorAPI api = editor.GetApi();
                if (api)
                {
                    api.GetWorldPath(response.activeWorkbenchFile);
                    if (response.activeWorkbenchFile != string.Empty)
                        response.openFiles.Insert(response.activeWorkbenchFile);
                    // GetActiveSubsceneLayer is a layer identifier, not necessarily a disk path.
                    // Do not publish it as a file or claim transient IsModifyingData means unsaved.
                    for (int i = 0; i < api.GetSelectedEntitiesCount(); i++)
                    {
                        IEntitySource source = api.GetSelectedEntity(i);
                        if (!source) continue;
                        IEntity entity = api.SourceToEntity(source);
                        if (!entity) continue;
                        EntityPrefabData prefab = entity.GetPrefabData();
                        if (prefab) response.selectedPrefabs.Insert(prefab.GetPrefabName());
                    }
                }
            }
            ScriptEditor scriptEditor = Workbench.GetModule(ScriptEditor);
            string scriptFile;
            if (scriptEditor && scriptEditor.GetCurrentFile(scriptFile))
                response.openFiles.Insert(scriptFile);
            return response;
        }
        if (req.command == "FocusAsset")
        {
            response.ok = Workbench.OpenResource(req.resource);
            if (!response.ok) response.error = "Workbench could not open this resource";
            return response;
        }
        if (req.command == "RefreshResources")
        {
            ResourceManager manager = Workbench.GetModule(ResourceManager);
            if (!manager)
            {
                response.ok = false;
                response.error = "Open Resource Manager before refreshing resources";
                return response;
            }
            // Rebuild only the changed resources supplied by the desktop; never guess a rescan API.
            if (req.resources && req.resources.Count() > 0)
                manager.RebuildResourceFiles(req.resources, "PC");
            return response;
        }
        if (req.command == "ReloadScripts")
        {
            ScriptEditor scripts = Workbench.GetModule(ScriptEditor);
            if (scripts)
                response.ok = scripts.ExecuteAction({"Scripts", "Reload Game Scripts"});
            else
                response.ok = false;
            if (!response.ok)
                response.error = "Script reload action unavailable. Verify the Script Editor menu path for your Workbench version in TeamHubNetApi.c";
            return response;
        }
        response.ok = false;
        response.error = "Unknown Forge command";
        return response;
    }
}
#endif
// Forge Workbench SVN acceptance: synthetic test branch only.
