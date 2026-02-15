package com.example.myapplication

import android.content.Context
import android.os.Bundle
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.TextView
import androidx.activity.ComponentActivity
import org.json.JSONArray
import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.*

class PatientDetailActivity : ComponentActivity() {

    private lateinit var tvPatientName: TextView
    private lateinit var tvPatientStatus: TextView
    private lateinit var tvJoinDate: TextView
    private lateinit var imgPatient: ImageView
    private lateinit var medicineHistoryLayout: LinearLayout

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_patient_detail)

        // Bind views
        tvPatientName = findViewById(R.id.tvPatientName)
        tvPatientStatus = findViewById(R.id.tvPatientStatus)
        tvJoinDate = findViewById(R.id.tvJoinDate)
        imgPatient = findViewById(R.id.imgPatient)
        medicineHistoryLayout = findViewById(R.id.medicineHistoryLayout)

        // Get bedId from intent (default to BO01)
        val bedId = intent.getStringExtra("BED_ID") ?: "BO01"

        // Load fake patient info
        loadFakePatientInfo(bedId)

        // Load local history
        loadHistory(bedId)

        // Simulate status updates locally
        simulateStatusUpdates(bedId)
    }

    private fun loadFakePatientInfo(bedId: String) {
        when (bedId) {
            "BO01" -> {
                tvPatientName.text = "John Doe"
                tvPatientStatus.text = "Stable"
                tvJoinDate.text = "📅 Joined: 1 August 2025"
            }
            "BO02" -> {
                tvPatientName.text = "Alice Smith"
                tvPatientStatus.text = "Under Observation"
                tvJoinDate.text = "📅 Joined: 3 August 2025"
            }
            "BO03" -> {
                tvPatientName.text = "Bob Lee"
                tvPatientStatus.text = "Recovering"
                tvJoinDate.text = "📅 Joined: 5 August 2025"
            }
            "BO04" -> {
                tvPatientName.text = "Mary Jane"
                tvPatientStatus.text = "Critical"
                tvJoinDate.text = "📅 Joined: 7 August 2025"
            }
        }

        // Set a placeholder image
        imgPatient.setImageResource(android.R.drawable.ic_menu_gallery)
    }

    // ================= Local History using SharedPreferences =================
    private fun saveHistoryEvent(bedId: String, status: String) {
        val prefs = getSharedPreferences("PatientHistory", Context.MODE_PRIVATE)
        val historyJson = prefs.getString(bedId, "[]")
        val historyArray = JSONArray(historyJson)

        val timestamp = SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.getDefault()).format(Date())
        val eventObj = JSONObject()
        eventObj.put("timestamp", timestamp)
        eventObj.put("status", status)

        historyArray.put(eventObj) // add new event
        prefs.edit().putString(bedId, historyArray.toString()).apply() // save updated history

        showHistory(historyArray)
    }

    private fun loadHistory(bedId: String) {
        val prefs = getSharedPreferences("PatientHistory", Context.MODE_PRIVATE)
        val historyJson = prefs.getString(bedId, "[]")
        val historyArray = JSONArray(historyJson)
        showHistory(historyArray)
    }

    private fun showHistory(historyArray: JSONArray) {
        medicineHistoryLayout.removeAllViews()
        for (i in 0 until historyArray.length()) {
            val eventObj = historyArray.getJSONObject(i)
            val timestamp = eventObj.getString("timestamp")
            val status = eventObj.getString("status")

            val tvMed = TextView(this).apply {
                text = "$timestamp → $status"
                textSize = 14f
                setTextColor(resources.getColor(android.R.color.black, theme))
                setPadding(0, 8, 0, 8)
            }
            medicineHistoryLayout.addView(tvMed)
        }
    }


    private fun simulateStatusUpdates(bedId: String) {
        // For demo purposes, randomly update status every time this activity opens
        val fakeStatuses = listOf("Stable", "Under Observation", "Recovering", "Critical")
        val randomStatus = fakeStatuses.random()

        // Update UI
        tvPatientStatus.text = randomStatus

        // Save to local history
        saveHistoryEvent(bedId, randomStatus)
    }
}