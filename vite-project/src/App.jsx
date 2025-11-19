import React, { useState, useEffect } from 'react';
import './App.css';

// Тестовые константы вместо контракта на Sepolia
const TEST_MOVES = ['🪨 Rock', '📄 Paper', '✂️ Scissors'];

function App() {
  const [userAddress, setUserAddress] = useState(null);
  const [gameHistory, setGameHistory] = useState([]);
  const [message, setMessage] = useState('');

  // Подключение кошелька (только для отображения)
  const connectWallet = async () => {
    if (window.ethereum) {
      try {
        const accounts = await window.ethereum.request({ method: 'eth_requestAccounts' });
        setUserAddress(accounts[0]);
      } catch (err) {
        console.error(err);
        alert('Error connecting wallet');
      }
    } else {
      alert('Please install MetaMask!');
    }
  };

  // Функция игры в тестовом режиме (без транзакции)
  const playGame = (playerMove) => {
    if (!userAddress) {
      alert('Connect wallet first!');
      return;
    }

    // Генерируем случайный ход контракта
    const contractMove = Math.floor(Math.random() * 3);

    // Вычисляем результат: 0 - ничья, 1 - игрок выиграл, 2 - проиграл
    let result;
    if (playerMove === contractMove) result = 0; // Draw
    else if ((playerMove + 1) % 3 === contractMove) result = 2; // Player loses
    else result = 1; // Player wins

    const newEntry = `You: ${TEST_MOVES[playerMove]}, Contract: ${TEST_MOVES[contractMove]} → ${
      result === 0 ? 'Draw' : result === 1 ? 'You Win! 🎉' : 'You Lose 😔'
    }`;

    setGameHistory([newEntry, ...gameHistory]);
    setMessage(`Last move: ${newEntry}`);
  };

  return (
    <div className="App">
      <h1>Rock Paper Scissors (Test Mode)</h1>

      {!userAddress ? (
        <button onClick={connectWallet}>Connect Wallet</button>
      ) : (
        <div>Connected: {userAddress.slice(0, 6)}...{userAddress.slice(-4)}</div>
      )}

      <div className="moves">
        {TEST_MOVES.map((move, index) => (
          <button
            key={index}
            onClick={() => playGame(index)}
            disabled={!userAddress}
          >
            {move}
          </button>
        ))}
      </div>

      {message && <div className="result">{message}</div>}

      <div className="history">
        {gameHistory.map((item, idx) => (
          <div key={idx} className="history-item">{item}</div>
        ))}
      </div>
    </div>
  );
}

export default App;
