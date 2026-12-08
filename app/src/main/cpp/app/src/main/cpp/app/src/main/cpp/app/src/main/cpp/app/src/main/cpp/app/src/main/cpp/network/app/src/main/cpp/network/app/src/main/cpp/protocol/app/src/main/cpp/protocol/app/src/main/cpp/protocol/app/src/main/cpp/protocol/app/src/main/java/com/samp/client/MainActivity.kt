package com.samp.client

import android.content.Intent
import android.os.Bundle
import android.widget.Toast
import androidx.appcompat.app.AppCompatActivity
import com.samp.client.databinding.ActivityMainBinding

class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        binding.btnConnect.setOnClickListener {
            val nickname = binding.etNickname.text.toString().trim()
            val host     = binding.etHost.text.toString().trim()
            val portStr  = binding.etPort.text.toString().trim()
            val password = binding.etPassword.text.toString()

            if (nickname.isEmpty()) {
                Toast.makeText(this, "Masukkan nickname", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }
            if (host.isEmpty()) {
                Toast.makeText(this, "Masukkan IP server", Toast.LENGTH_SHORT).show()
                return@setOnClickListener
            }

            val port = portStr.toIntOrNull() ?: 7777

            val intent = Intent(this, GameActivity::class.java).apply {
                putExtra("host",     host)
                putExtra("port",     port)
                putExtra("nickname", nickname)
                putExtra("password", password)
            }
            startActivity(intent)
        }
    }
}
