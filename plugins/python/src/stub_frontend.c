/*
 * Livehime does not expose the OBS frontend API. OBS Studio 32.0.4's
 * obs-scripting-python.c calls add_python_frontend_funcs unconditionally;
 * this no-op satisfies that reference for a UI-less Python build.
 */
#define PY_SSIZE_T_CLEAN
#include <Python.h>

void add_python_frontend_funcs(PyObject *module)
{
	(void)module;
}
