package com.samp.client

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import androidx.appcompat.app.AppCompatActivity
import com.samp.client.databinding.ActivityGameBinding
import org.json.JSONArray

class GameActivity : AppCompatActivity() {

    private lateinit var binding: ActivityGameBinding
    private val handler = Handler(Looper.getMainLooper())
    private var tickRunnable: Runnable? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityGameBinding.inflate(layoutInflater)
        setContentView(binding.root)

        val host     = intent.getStringExtra("host") ?: return
        val port     = intent.getIntExtra("port", 7777)
        val nickname = intent.getStringExtra("nickname") ?: "Player"
        val password = intent.getStringExtra("password") ?: ""

        nativeConnect(host, port, nickname, password)
        startGameLoop()

        binding.btnSend.setOnClickListener {
            val msg = binding.etChat.text.toString().trim()
            if (msg.isNotEmpty()) {
                nativeSendChat(msg)
                binding.etChat.setText("")
            }
        }

        binding.btnPlayers.setOnClickListener {
            if (binding.tvPlayerList.visibility == android.view.View.GONE) {
                updatePlayerList()
                binding.tvPlayerList.visibility = android.view.View.VISIBLE
            } else {
                binding.tvPlayerList.visibility = android.view.View.GONE
            }
        }
    }

    private fun startGameLoop() {
        tickRunnable = object : Runnable {
            override fun run() {
                nativeTick()
                updateChat()
                binding.tvPing.text = "Ping: ${nativeGetPing()}ms"
                handler.postDelayed(this, 50)
            }
        }
        handler.post(tickRunnable!!)
    }

    private fun updateChat() {
        val json = nativeGetPendingMessages()
        val arr  = JSONArray(json)
        val sb   = StringBuilder()
        for (i in 0 until arr.length()) {
            val obj = arr.getJSONObject(i)
            sb.append(obj.getString("text")).append("\n")
        }
        if (sb.isNotEmpty()) {
            binding.tvChat.append(sb)
        }
    }

    private fun updatePlayerList() {
        val json = nativeGetPlayerList()
        val arr  =
