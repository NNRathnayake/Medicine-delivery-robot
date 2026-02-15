package com.example.myapplication

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.view.View
import android.webkit.WebView
import android.widget.Button
import android.widget.EditText
import androidx.activity.ComponentActivity

class NurseActivity : ComponentActivity() {

    private lateinit var etSearchPatient: EditText
    private lateinit var btnBO01: Button
    private lateinit var btnBO02: Button
    private lateinit var btnBO03: Button
    private lateinit var btnBO04: Button
    private lateinit var btnUpcomingStream: Button

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_nurse)

        // --- 3D Robot WebView ---
        val robotWebView: WebView = findViewById(R.id.robot3DWebView)
        robotWebView.settings.javaScriptEnabled = true
        robotWebView.settings.loadWithOverviewMode = true
        robotWebView.settings.useWideViewPort = true
        robotWebView.loadUrl("file:///android_asset/car3d.html") // Local 3D model

        // --- Patient Bed Buttons ---
        etSearchPatient = findViewById(R.id.etSearchPatient)
        btnBO01 = findViewById(R.id.btnBO01)
        btnBO02 = findViewById(R.id.btnBO02)
        btnBO03 = findViewById(R.id.btnBO03)
        btnBO04 = findViewById(R.id.btnBO04)

        setupSearch()

        // Open patient detail on button click (dummy bed IDs)
        btnBO01.setOnClickListener { openPatientDetail("BO01") }
        btnBO02.setOnClickListener { openPatientDetail("BO02") }
        btnBO03.setOnClickListener { openPatientDetail("BO03") }
        btnBO04.setOnClickListener { openPatientDetail("BO04") }

        // --- Stream Button ---
        btnUpcomingStream = findViewById(R.id.btnUpcomingStream)
        btnUpcomingStream.setOnClickListener {
            // Use a safe placeholder URL
            val url = getString(R.string.stream_url) // Defined in strings.xml
            val streamIntent = Intent(Intent.ACTION_VIEW)
            streamIntent.data = Uri.parse(url)
            startActivity(streamIntent)
        }
    }

    private fun openPatientDetail(bedId: String) {
        val intent = Intent(this, PatientDetailActivity::class.java)
        intent.putExtra("BED_ID", bedId)
        startActivity(intent)
    }

    private fun setupSearch() {
        val bedButtons = listOf(btnBO01, btnBO02, btnBO03, btnBO04)

        etSearchPatient.addTextChangedListener(object : android.text.TextWatcher {
            override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}

            override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {
                val query = s.toString().trim().uppercase()
                for (button in bedButtons) {
                    button.visibility =
                        if (button.text.toString().contains(query)) View.VISIBLE else View.GONE
                }
            }

            override fun afterTextChanged(s: android.text.Editable?) {}
        })
    }
}