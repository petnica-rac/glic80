# Inputs:
#  -DOUTPUT=/path/to/git_version.h
#  -DWORKDIR=/path/to/repo

if(NOT DEFINED OUTPUT)
  message(FATAL_ERROR "OUTPUT not set")
endif()
if(NOT DEFINED WORKDIR)
  message(FATAL_ERROR "WORKDIR not set")
endif()

find_program(GIT_EXE git)

# Defaults if git is unavailable (e.g., source tarball)
set(GIT_COMMIT "unknown")
set(GIT_DESCRIBE "unknown")
set(GIT_BRANCH "unknown")
set(GIT_DIRTY "0")

if(GIT_EXE)
  execute_process(
    COMMAND "${GIT_EXE}" rev-parse --verify HEAD
    WORKING_DIRECTORY "${WORKDIR}"
    RESULT_VARIABLE _r
    OUTPUT_VARIABLE _commit
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  if(_r EQUAL 0)
    set(GIT_COMMIT "${_commit}")

    execute_process(
      COMMAND "${GIT_EXE}" describe --always --dirty --tags
      WORKING_DIRECTORY "${WORKDIR}"
      RESULT_VARIABLE _r_desc
      OUTPUT_VARIABLE _desc
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(_r_desc EQUAL 0 AND _desc)
      set(GIT_DESCRIBE "${_desc}")
    endif()

    execute_process(
      COMMAND "${GIT_EXE}" rev-parse --abbrev-ref HEAD
      WORKING_DIRECTORY "${WORKDIR}"
      RESULT_VARIABLE _r_branch
      OUTPUT_VARIABLE _branch
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(_r_branch EQUAL 0 AND _branch)
      set(GIT_BRANCH "${_branch}")
    endif()

    execute_process(
      COMMAND "${GIT_EXE}" status --porcelain
      WORKING_DIRECTORY "${WORKDIR}"
      RESULT_VARIABLE _r_status
      OUTPUT_VARIABLE _status
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(_r_status EQUAL 0 AND _status)
      set(GIT_DIRTY "1")
    endif()
  endif()
endif()

# Escape double quotes/backslashes for C string literals
function(c_escape out in)
  set(s "${in}")
  string(REPLACE "\\" "\\\\" s "${s}")
  string(REPLACE "\"" "\\\"" s "${s}")
  set(${out} "${s}" PARENT_SCOPE)
endfunction()

c_escape(GIT_COMMIT_ESC   "${GIT_COMMIT}")
c_escape(GIT_DESCRIBE_ESC "${GIT_DESCRIBE}")
c_escape(GIT_BRANCH_ESC   "${GIT_BRANCH}")

set(content
"// Generated at build time. Do not edit.
#pragma once

#define GIT_COMMIT   \"${GIT_COMMIT_ESC}\"
#define GIT_DESCRIBE \"${GIT_DESCRIBE_ESC}\"
#define GIT_BRANCH   \"${GIT_BRANCH_ESC}\"
#define GIT_DIRTY    ${GIT_DIRTY}
")

# Only overwrite if changed (prevents unnecessary rebuilds)
get_filename_component(out_dir "${OUTPUT}" DIRECTORY)
file(MAKE_DIRECTORY "${out_dir}")

set(tmp "${OUTPUT}.tmp")
file(WRITE "${tmp}" "${content}")

if(EXISTS "${OUTPUT}")
  file(SHA256 "${OUTPUT}" oldhash)
  file(SHA256 "${tmp}" newhash)
  if(oldhash STREQUAL newhash)
    file(REMOVE "${tmp}")
    return()
  endif()
endif()

file(RENAME "${tmp}" "${OUTPUT}")
