@file:OptIn(androidx.media3.common.util.UnstableApi::class)

package com.example.myapplication

import android.net.Uri
import android.os.Bundle
import android.util.Log
import android.view.View
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.Button
import androidx.compose.material3.Text
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.viewinterop.AndroidView
import androidx.lifecycle.ViewModel
import androidx.lifecycle.ViewModelProvider
import androidx.lifecycle.viewmodel.compose.viewModel
import androidx.media3.common.MediaItem
import androidx.media3.common.Player
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.ui.PlayerView
import androidx.media3.ui.AspectRatioFrameLayout
import com.example.myapplication.ui.theme.MyApplicationTheme
import kotlinx.coroutines.*

class AdminActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        window.decorView.systemUiVisibility = (
                View.SYSTEM_UI_FLAG_FULLSCREEN or
                        View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
                        View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                )

        setContent {
            MyApplicationTheme {
                AdminScreen()
            }
        }
    }
}

class RoboViewModel(private val context: android.content.Context) : ViewModel() {

    val videoPlayer: ExoPlayer by lazy { ExoPlayer.Builder(context).build() }
    private val audioPlayer: ExoPlayer by lazy { ExoPlayer.Builder(context).build() }

    fun playExpression(expression: String) {
        val resName = when (expression) {
            "happy" -> "happy_face"
            "sad" -> "sad_face"
            else -> "happy_face"
        }

        val uri = Uri.parse("android.resource://${context.packageName}/raw/$resName")
        val mediaItem = MediaItem.fromUri(uri)

        videoPlayer.stop()
        videoPlayer.clearMediaItems()
        videoPlayer.setMediaItem(mediaItem)
        videoPlayer.repeatMode = if (expression == "happy") Player.REPEAT_MODE_ONE else Player.REPEAT_MODE_OFF
        videoPlayer.prepare()
        videoPlayer.play()
        Log.d("RoboVM", "Playing expression: $expression")
    }

    suspend fun playAudioSequential(vararg audioFileNames: String) {
        for (fileName in audioFileNames) {
            val audioUri = Uri.parse("android.resource://${context.packageName}/raw/$fileName")
            val mediaItem = MediaItem.fromUri(audioUri)
            audioPlayer.setMediaItem(mediaItem)
            audioPlayer.repeatMode = Player.REPEAT_MODE_OFF
            audioPlayer.prepare()
            audioPlayer.play()
            Log.d("RoboVM", "Playing audio: $fileName")
            while (audioPlayer.playbackState != Player.STATE_ENDED) {
                delay(100)
            }
        }
    }

    override fun onCleared() {
        super.onCleared()
        videoPlayer.release()
        audioPlayer.release()
    }
}

@Composable
fun AdminScreen() {
    var startRobo by remember { mutableStateOf(false) }
    val context = LocalContext.current
    val roboVM: RoboViewModel = viewModel(factory = object : ViewModelProvider.Factory {
        override fun <T : ViewModel> create(modelClass: Class<T>): T {
            @Suppress("UNCHECKED_CAST")
            return RoboViewModel(context) as T
        }
    })

    val scope = rememberCoroutineScope()

    LaunchedEffect(Unit) {
        // Fake simulated updates for demo
        while (true) {
            delay(5000)
            roboVM.playExpression(listOf("happy", "sad").random())
            scope.launch {
                roboVM.playAudioSequential(listOf("greetings", "takemed", "thanku").random())
            }
        }
    }

    Box(modifier = Modifier.fillMaxSize()) {
        if (!startRobo) {
            Button(
                onClick = {
                    startRobo = true
                    roboVM.playExpression("happy")
                },
                modifier = Modifier.fillMaxSize()
            ) {
                Text("Robo Face", style = MaterialTheme.typography.titleLarge)
            }
        }

        if (startRobo) {
            RoboFacePlayer(roboVM)
        }
    }
}

@Composable
fun RoboFacePlayer(roboVM: RoboViewModel) {
    val exoPlayer = roboVM.videoPlayer
    AndroidView(
        factory = { context ->
            PlayerView(context).apply {
                player = exoPlayer
                useController = false
                setBackgroundColor(android.graphics.Color.BLACK)
                resizeMode = AspectRatioFrameLayout.RESIZE_MODE_FIT
            }
        },
        modifier = Modifier.fillMaxSize()
    )
}