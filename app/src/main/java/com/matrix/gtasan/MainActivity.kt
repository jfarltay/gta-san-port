package com.matrix.gtasan

import android.app.Activity
import android.os.Bundle
import android.content.Intent
import android.net.Uri
import android.widget.Button
import android.widget.TextView
import android.widget.Toast

class MainActivity : Activity() {
    private lateinit var status: TextView
    private val installer by lazy { GameInstaller(this) }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)
        status = findViewById(R.id.statusText)

        findViewById<Button>(R.id.folderButton).setOnClickListener {
            val intent = Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).apply {
                addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION)
            }
            startActivityForResult(intent, REQUEST_FOLDER)
        }
        findViewById<Button>(R.id.zipButton).setOnClickListener {
            val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                type = "application/zip"
                addCategory(Intent.CATEGORY_OPENABLE)
                addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
            }
            startActivityForResult(intent, REQUEST_ZIP)
        }
        findViewById<Button>(R.id.playButton).setOnClickListener {
            Toast.makeText(this, getString(R.string.not_ready), Toast.LENGTH_LONG).show()
        }
    }

    @Deprecated("Use Activity Result APIs in a later UI refactor")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK) return
        val uri: Uri = data?.data ?: return
        when (requestCode) {
            REQUEST_FOLDER -> {
                contentResolver.takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION)
                status.text = "Checking selected folder…"
                Thread {
                    val result = installer.importFolder(uri)
                    runOnUiThread { status.text = result }
                }.start()
            }
            REQUEST_ZIP -> {
                status.text = "Importing ZIP…"
                Thread {
                    val result = installer.importZip(uri)
                    runOnUiThread { status.text = result }
                }.start()
            }
        }
    }

    companion object {
        private const val REQUEST_FOLDER = 101
        private const val REQUEST_ZIP = 102
    }
}
