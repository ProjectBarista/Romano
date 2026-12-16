// Copyright 2023-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

package org.citra.citra_emu.utils

import android.content.Intent
import android.net.Uri
import android.provider.DocumentsContract
import androidx.documentfile.provider.DocumentFile
import androidx.fragment.app.FragmentActivity
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import org.citra.citra_emu.R
import org.citra.citra_emu.fragments.CitraDirectoryDialogFragment
import org.citra.citra_emu.fragments.CopyDirProgressDialogFragment
import org.citra.citra_emu.fragments.SelectUserDirectoryDialogFragment
import org.citra.citra_emu.model.SetupCallback
import org.citra.citra_emu.viewmodel.HomeViewModel

/**
 * User directory selection and initialization.
 */
class CitraDirectoryHelper(
    private val fragmentActivity: FragmentActivity,
    private val lostPermission: Boolean
) {
    fun showCitraDirectoryDialog(
        result: Uri,
        callback: SetupCallback? = null,
        buttonState: () -> Unit
    ) {
        fragmentActivity.lifecycleScope.launch {
            val safe = withContext(Dispatchers.IO) { isRomanoDirectory(result) }
            if (fragmentActivity.supportFragmentManager.isStateSaved) return@launch
            if (!safe) {
                SelectUserDirectoryDialogFragment.newInstance(
                    fragmentActivity,
                    R.string.invalid_selection,
                    R.string.romano_profile_required
                ).show(
                    fragmentActivity.supportFragmentManager,
                    SelectUserDirectoryDialogFragment.TAG
                )
                return@launch
            }

            confirmDirectory(result, callback, buttonState)
        }
    }

    // Native initialization writes logs and settings immediately. Inspect the selected tree
    // before persisting its URI, copying data, or allowing the native core to open it.
    private fun isRomanoDirectory(uri: Uri): Boolean {
        if (uri == PermissionsHandler.citraDirectory) return true

        return try {
            val children = DocumentsContract.buildChildDocumentsUriUsingTree(
                uri,
                DocumentsContract.getTreeDocumentId(uri)
            )
            val columns = arrayOf(DocumentsContract.Document.COLUMN_DISPLAY_NAME)
            val resolver = fragmentActivity.contentResolver
            val empty = resolver.query(children, columns, null, null, null)?.use {
                !it.moveToFirst()
            } ?: return false
            if (empty) return true

            val logs = DocumentFile.fromTreeUri(fragmentActivity, uri)?.findFile("log")
                ?: return false
            logs.findFile("romano_log.txt") != null || logs.findFile("romano_log.old.txt") != null
        } catch (_: Exception) {
            false
        }
    }

    private fun confirmDirectory(result: Uri, callback: SetupCallback?, buttonState: () -> Unit) {
        val citraDirectoryDialog = CitraDirectoryDialogFragment.newInstance(
            fragmentActivity,
            result.toString(),
            CitraDirectoryDialogFragment.Listener { moveData: Boolean, path: Uri ->
                val previous = PermissionsHandler.citraDirectory
                // Re-selecting the existing directory requires no copying.
                if (path == previous && !lostPermission) {
                    return@Listener
                }

                val takeFlags = Intent.FLAG_GRANT_WRITE_URI_PERMISSION or
                    Intent.FLAG_GRANT_READ_URI_PERMISSION
                fragmentActivity.contentResolver.takePersistableUriPermission(
                    path,
                    takeFlags
                )
                if (!moveData || previous.toString().isEmpty()) {
                    initializeCitraDirectory(path)
                    buttonState()
                    val viewModel = ViewModelProvider(fragmentActivity)[HomeViewModel::class.java]
                    viewModel.setUserDir(fragmentActivity, path.path!!)
                    viewModel.setPickingUserDir(false)
                    return@Listener
                }

                // If user check move data, show copy progress dialog.
                CopyDirProgressDialogFragment.newInstance(
                    fragmentActivity,
                    previous,
                    path,
                    callback
                )
                    ?.show(
                        fragmentActivity.supportFragmentManager,
                        CopyDirProgressDialogFragment.TAG
                    )
            }
        )
        citraDirectoryDialog.show(
            fragmentActivity.supportFragmentManager,
            CitraDirectoryDialogFragment.TAG
        )
    }

    companion object {
        fun initializeCitraDirectory(path: Uri) {
            PermissionsHandler.setCitraDirectory(path.toString())
            DirectoryInitialization.resetCitraDirectoryState()
            DirectoryInitialization.start()
        }
    }
}
