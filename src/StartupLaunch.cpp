#include "StartupLaunch.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Roster.h>
#include <StorageDefs.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

extern const char *app_sig;

static const char *startup_name = "DateReplicant";

static status_t startupDirectory(BPath &path) {
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;

	return path.Append("boot/launch");
}
//---------------------------------------------------------------------------------------------------------------------------------//


static bool isDateReplicant(const BEntry &entry) {
	if (!entry.IsFile())
		return false;

	BFile file(&entry, B_READ_ONLY);
	BAppFileInfo info(&file);
	info.SetInfoLocation(B_USE_RESOURCES);
	char signature[B_MIME_TYPE_LENGTH];
	return info.GetSignature(signature) == B_OK && strcmp(signature, app_sig) == 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


static status_t copyApplication(BFile &source, BFile &destination) {
	char buffer[16384];
	ssize_t count;
	while ((count = source.Read(buffer, sizeof(buffer))) > 0) {
		ssize_t written = destination.Write(buffer, count);
		if (written != count)
			return written < 0 ? written : B_IO_ERROR;
	}
	if (count < 0)
		return count;

	BNodeInfo info(&destination);
	status_t status = info.SetType("application/x-vnd.Be-elfexecutable");
	if (status == B_OK)
		status = destination.SetPermissions(0755);
	if (status == B_OK)
		status = destination.Sync();
	return status;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool isStartupLaunchEnabled() {
	BPath path;
	if (startupDirectory(path) != B_OK || path.Append(startup_name) != B_OK)
		return false;

	return isDateReplicant(BEntry(path.Path(), false));
}
//---------------------------------------------------------------------------------------------------------------------------------//


status_t setStartupLaunchEnabled(bool enabled) {
	BPath directory;
	status_t status = startupDirectory(directory);
	if (status != B_OK)
		return status;

	BPath target(directory);
	status = target.Append(startup_name);
	if (status != B_OK)
		return status;

	BEntry entry(target.Path(), false);
	struct stat entry_stat;
	status = entry.InitCheck();
	if (status == B_OK)
		status = entry.GetStat(&entry_stat);
	if (status == B_OK) {
		if (!isDateReplicant(entry))
			return enabled ? B_FILE_EXISTS : B_OK;
		return enabled ? B_OK : entry.Remove();
	}
	if (status != B_ENTRY_NOT_FOUND || !enabled)
		return status == B_ENTRY_NOT_FOUND ? B_OK : status;

	app_info app;
	status = be_app->GetAppInfo(&app);
	if (status != B_OK)
		return status;
	BFile source(&app.ref, B_READ_ONLY);
	status = source.InitCheck();
	if (status != B_OK)
		return status;

	status = create_directory(directory.Path(), 0755);
	if (status != B_OK)
		return status;

	BPath staging(directory);
	status = staging.Append(".DateReplicant-XXXXXX");
	if (status != B_OK)
		return status;
	// The boot launch glob skips dotfiles, including any unfinished copy.
	char temporary[B_PATH_NAME_LENGTH];
	if (strlcpy(temporary, staging.Path(), sizeof(temporary)) >= sizeof(temporary))
		return B_NAME_TOO_LONG;
	int fd = mkstemp(temporary);
	if (fd < 0)
		return errno;
	close(fd);

	{
		BFile destination(temporary, B_WRITE_ONLY);
		status = destination.InitCheck();
		if (status == B_OK)
			status = copyApplication(source, destination);
	}
	BEntry staged_entry(temporary, false);
	if (status == B_OK)
		status = staged_entry.Rename(target.Path(), false);
	if (status != B_OK)
		unlink(temporary);
	return status;
}
//---------------------------------------------------------------------------------------------------------------------------------//
