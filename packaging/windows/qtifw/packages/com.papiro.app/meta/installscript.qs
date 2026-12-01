function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();

    if (systemInfo.productType === "windows") {
        component.addOperation("CreateShortcut",
            "@TargetDir@/bin/Papiro.exe",
            "@StartMenuDir@/Papiro.lnk",
            "workingDirectory=@TargetDir@/bin",
            "iconPath=@TargetDir@/bin/Papiro.exe", "iconId=0",
            "description=Papiro Text Editor");

        component.addOperation("CreateShortcut",
            "@TargetDir@/bin/Papiro.exe",
            "@DesktopDir@/Papiro.lnk",
            "workingDirectory=@TargetDir@/bin",
            "iconPath=@TargetDir@/bin/Papiro.exe", "iconId=0",
            "description=Papiro Text Editor");
    }
}
