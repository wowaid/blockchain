// Конфигурация - ЗАМЕНИТЕ НА СВОИ ДАННЫЕ
const CONTRACT_ADDRESS = "0x5B38Da6a701c568545dCfcB03FcB875f56beddC4";
const CONTRACT_ABI = [
  {
    "anonymous": false,
    "inputs": [
      {"indexed": true, "internalType": "address", "name": "player", "type": "address"},
      {"indexed": false, "internalType": "uint8", "name": "userMove", "type": "uint8"},
      {"indexed": false, "internalType": "uint8", "name": "contractMove", "type": "uint8"},
      {"indexed": false, "internalType": "uint8", "name": "result", "type": "uint8"}
    ],
    "name": "GamePlayed",
    "type": "event"
  },
  {
    "inputs": [
      {"internalType": "uint8", "name": "userMove", "type": "uint8"}
    ],
    "name": "play",
    "outputs": [],
    "stateMutability": "nonpayable",
    "type": "function"
  }
];


let provider;
let signer;
let contract;
let userAddress;

// Инициализация приложения
async function initApp() {
    console.log("Initializing app...");
    
    // Проверяем наличие Ethereum провайдера
    if (typeof window.ethereum !== 'undefined') {
        console.log("MetaMask is installed!");
        
        try {
            provider = new ethers.providers.Web3Provider(window.ethereum);
            signer = provider.getSigner();
            
            // Создаем экземпляр контракта
            contract = new ethers.Contract(CONTRACT_ADDRESS, CONTRACT_ABI, signer);
            console.log("Contract instance created");
            
            setupEventListeners();
            
            // Проверяем, не подключен ли уже кошелек
            checkConnectedWallet();
            
        } catch (error) {
            console.error('Error initializing app:', error);
            showError('Error initializing: ' + error.message);
        }
    } else {
        console.log("MetaMask is not installed");
        showError('Please install MetaMask to use this dApp!');
        document.getElementById('connectWallet').disabled = true;
        document.getElementById('connectWallet').textContent = 'Install MetaMask';
    }
}

// Проверка уже подключенного кошелька
async function checkConnectedWallet() {
    try {
        const accounts = await window.ethereum.request({ method: 'eth_accounts' });
        if (accounts.length > 0) {
            userAddress = accounts[0];
            updateWalletUI();
            loadGameHistory();
        }
    } catch (error) {
        console.error('Error checking connected wallet:', error);
    }
}

// Настройка обработчиков событий
function setupEventListeners() {
    // Подключение кошелька
    document.getElementById('connectWallet').addEventListener('click', connectWallet);
    
    // Кнопки выбора
    document.querySelectorAll('.choice').forEach(button => {
        button.addEventListener('click', (e) => {
            const move = parseInt(e.target.dataset.move);
            playGame(move);
        });
    });

    // Слушаем изменения аккаунтов в MetaMask
    if (window.ethereum) {
        window.ethereum.on('accountsChanged', (accounts) => {
            if (accounts.length === 0) {
                // User disconnected wallet
                userAddress = null;
                document.getElementById('walletAddress').textContent = '';
                document.getElementById('gameHistory').innerHTML = '';
            } else {
                // User switched accounts
                userAddress = accounts[0];
                updateWalletUI();
                loadGameHistory();
            }
        });
    }
}

// Подключение кошелька
async function connectWallet() {
    try {
        console.log("Connecting wallet...");
        
        // Показываем состояние загрузки
        const connectButton = document.getElementById('connectWallet');
        connectButton.textContent = 'Connecting...';
        connectButton.disabled = true;

        // Запрос доступа к аккаунтам
        const accounts = await window.ethereum.request({ 
            method: 'eth_requestAccounts' 
        });
        
        console.log("Connected accounts:", accounts);
        
        userAddress = accounts[0];
        updateWalletUI();
        
        // Загружаем историю игр
        await loadGameHistory();
        
        // Восстанавливаем кнопку
        connectButton.textContent = 'Connected';
        
    } catch (error) {
        console.error('Error connecting wallet:', error);
        
        // Восстанавливаем кнопку при ошибке
        const connectButton = document.getElementById('connectWallet');
        connectButton.textContent = 'Connect Wallet';
        connectButton.disabled = false;
        
        if (error.code === 4001) {
            showError('Please connect your wallet to continue.');
        } else {
            showError('Error connecting wallet: ' + error.message);
        }
    }
}

// Обновление UI кошелька
function updateWalletUI() {
    if (userAddress) {
        const shortAddress = `${userAddress.slice(0, 6)}...${userAddress.slice(-4)}`;
        document.getElementById('walletAddress').textContent = `Connected: ${shortAddress}`;
        document.getElementById('connectWallet').textContent = 'Connected';
        document.getElementById('connectWallet').disabled = true;
    }
}

// Игра - вызов контракта
async function playGame(playerMove) {
    try {
        if (!userAddress) {
            showError('Please connect your wallet first!');
            return;
        }

        console.log(`Playing move: ${playerMove}`);
        
        // Показываем состояние загрузки
        const buttons = document.querySelectorAll('.choice');
        buttons.forEach(btn => btn.disabled = true);

        // Вызов функции play() в контракте
        const transaction = await contract.play(playerMove);
        console.log("Transaction sent:", transaction.hash);
        
        showMessage('Transaction sent! Waiting for confirmation...');
        
        // Ждем подтверждения транзакции
        await transaction.wait();
        console.log("Transaction confirmed");
        
        showMessage('Move completed! Check your game history.');
        
        // Обновляем историю
        await loadGameHistory();
        
        // Восстанавливаем кнопки
        buttons.forEach(btn => btn.disabled = false);
        
    } catch (error) {
        console.error('Error playing game:', error);
        
        // Восстанавливаем кнопки при ошибке
        const buttons = document.querySelectorAll('.choice');
        buttons.forEach(btn => btn.disabled = false);
        
        showError('Error: ' + (error.message || 'Transaction failed'));
    }
}

// Загрузка истории игр
async function loadGameHistory() {
    try {
        if (!userAddress) return;

        console.log("Loading game history...");
        
        // ЗАМЕНИТЕ ЭТУ ЧАСТЬ НА РЕАЛЬНЫЕ ФУНКЦИИ ВАШЕГО КОНТРАКТА
        // Пример: const games = await contract.getPlayerGames(userAddress);
        
        // Временная заглушка - удалите когда добавите реальные вызовы
        const historyElement = document.getElementById('gameHistory');
        historyElement.innerHTML = '<div class="history-item">No games played yet</div>';
        
        console.log("History loaded");
        
    } catch (error) {
        console.error('Error loading history:', error);
        document.getElementById('gameHistory').innerHTML = 
            '<div class="history-item">Error loading history</div>';
    }
}

// Вспомогательные функции для уведомлений
function showError(message) {
    alert('Error: ' + message); // Можно заменить на красивый toast
}

function showMessage(message) {
    alert(message); // Можно заменить на красивый toast
}

function moveToString(move) {
    const moves = ['🪨 Rock', '📄 Paper', '✂️ Scissors'];
    return moves[parseInt(move)] || 'Unknown';
}

function getResultText(result) {
    const results = ['Draw', 'You Win! 🎉', 'You Lose 😔'];
    return results[parseInt(result)] || 'Unknown';
}

// Запуск приложения
document.addEventListener('DOMContentLoaded', initApp);