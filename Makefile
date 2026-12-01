## Haiku Generic Makefile ##

NAME = DateReplicant
TYPE = APP
APP_MIME_SIG = application/x-vnd.Be-SimpleDate

SRCS = \
	src/main.cpp \
	src/DatePreferences.cpp \
	src/PreferencesTools.cpp \
	src/DateFormatter.cpp \
	src/DateView.cpp \
	src/DateTextView.cpp \
	src/ReplicantMenu.cpp \
	src/SettingsWindow.cpp \
	src/StartupLaunch.cpp \
	src/AboutWindow.cpp

RDEFS = resources/DateReplicant.rdef
RSRCS =

LIBS = be translation $(STDCPPLIBS)
LIBPATHS =
SYSTEM_INCLUDE_PATHS =
LOCAL_INCLUDE_PATHS = src

OPTIMIZE := FULL
LOCALES =
DEFINES =
WARNINGS = ALL
SYMBOLS :=
DEBUGGER :=
COMPILER_FLAGS = -std=c++17 -Woverloaded-virtual -Wwrite-strings
LINKER_FLAGS =
DRIVER_PATH =

DEVEL_DIRECTORY := \
	$(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine

PACKAGE_REVISION ?= 1
HPKG_OUTPUT_DIR ?= dist

.PHONY: hpkg
hpkg: default
	@set -eu; \
	arch=$$(getarch); \
	version=$$(awk '/^[[:space:]]*major[[:space:]]*=/ { major = $$3 } \
		/^[[:space:]]*middle[[:space:]]*=/ { middle = $$3 } \
		/^[[:space:]]*minor[[:space:]]*=/ { minor = $$3 } \
		END { gsub(/,/, "", major); gsub(/,/, "", middle); gsub(/,/, "", minor); \
			if (major !~ /^[0-9]+$$/ || middle !~ /^[0-9]+$$/ || minor !~ /^[0-9]+$$/) exit 1; \
			printf "%s.%s", major, middle; if (minor != 0) printf ".%s", minor }' "$(RDEFS)"); \
	revision="$(PACKAGE_REVISION)"; \
	case "$$revision" in ''|0*|*[!0-9]*) echo "PACKAGE_REVISION must be a positive integer." >&2; exit 1;; esac; \
	package_name="datereplicant-$$version-$$revision-$$arch.hpkg"; \
	mkdir -p "$(HPKG_OUTPUT_DIR)"; \
	output="$(HPKG_OUTPUT_DIR)/$$package_name"; \
	if [ -e "$$output" ]; then echo "Package already exists: $$output" >&2; exit 1; fi; \
	stage=$$(mktemp -d "$(HPKG_OUTPUT_DIR)/.datereplicant.XXXXXX"); \
	trap 'rm -rf "$$stage"' 0; \
	trap 'exit 1' HUP INT TERM; \
	root="$$stage/root"; \
	mkdir -p "$$root/apps" "$$root/data/deskbar/menu/Applications" "$$root/data/licenses"; \
	cp "$(TARGET)" "$$root/apps/$(NAME)"; \
	mimeset -f "$$root/apps/$(NAME)"; \
	ln -s "../../../../apps/$(NAME)" "$$root/data/deskbar/menu/Applications/$(NAME)"; \
	printf '%s\n' 'No licence terms are included in the original Date 0.01 source.' \
		> "$$root/data/licenses/DateReplicant-Unspecified"; \
	sed -e "s/@VERSION@/$$version/g" -e "s/@REVISION@/$$revision/g" \
		-e "s/@ARCH@/$$arch/g" resources/PackageInfo.in > "$$root/.PackageInfo"; \
	package create -C "$$root" "$$stage/$$package_name"; \
	mv -n "$$stage/$$package_name" "$$output"; \
	if [ -e "$$stage/$$package_name" ]; then echo "Package already exists: $$output" >&2; exit 1; fi; \
	echo "Created $$output"
