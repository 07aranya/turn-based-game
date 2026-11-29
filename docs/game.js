/**
 * Battle Gauntlet - Web Edition
 * 1:1 High-Fidelity Browser Port of C++17 / SFML 3 Turn-Based RPG
 */

(function() {
    'use strict';

    const canvas = document.getElementById('gameCanvas');
    const ctx = canvas.getContext('2d');
    const W = 800;
    const H = 600;

    // -------------------------------------------------------------
    // 1. PROCEDURAL RETRO AUDIO SYNTHESIS (Web Audio API)
    // -------------------------------------------------------------
    let audioCtx = null;
    let audioEnabled = true;
    let bgmOsc = null;
    let bgmGain = null;
    let bgmTimer = null;

    function initAudio() {
        if (!audioCtx) {
            const AudioContextClass = window.AudioContext || window.webkitAudioContext;
            if (AudioContextClass) {
                audioCtx = new AudioContextClass();
            }
        }
        if (audioCtx && audioCtx.state === 'suspended') {
            audioCtx.resume();
        }
    }

    function playTone(freqStart, freqEnd, duration, volume = 0.25, type = 'square') {
        if (!audioEnabled || !audioCtx) return;
        try {
            const osc = audioCtx.createOscillator();
            const gain = audioCtx.createGain();
            osc.type = type;
            const now = audioCtx.currentTime;
            osc.frequency.setValueAtTime(freqStart, now);
            osc.frequency.exponentialRampToValueAtTime(Math.max(10, freqEnd), now + duration);
            gain.gain.setValueAtTime(volume, now);
            gain.gain.linearRampToValueAtTime(0.01, now + duration);
            osc.connect(gain);
            gain.connect(audioCtx.destination);
            osc.start(now);
            osc.stop(now + duration);
        } catch (e) {}
    }

    function playChime(freqs, stepDuration = 0.08, volume = 0.2) {
        if (!audioEnabled || !audioCtx) return;
        try {
            const now = audioCtx.currentTime;
            freqs.forEach((freq, idx) => {
                const osc = audioCtx.createOscillator();
                const gain = audioCtx.createGain();
                osc.type = 'triangle';
                const startTime = now + idx * stepDuration;
                osc.frequency.setValueAtTime(freq, startTime);
                gain.gain.setValueAtTime(volume, startTime);
                gain.gain.linearRampToValueAtTime(0.01, startTime + stepDuration * 1.5);
                osc.connect(gain);
                gain.connect(audioCtx.destination);
                osc.start(startTime);
                osc.stop(startTime + stepDuration * 1.5);
            });
        } catch (e) {}
    }

    function playBgmNote() {
        if (!audioEnabled || !audioCtx) return;
        const notes = [110, 110, 130.81, 146.83, 110, 110, 164.81, 146.83];
        const step = Math.floor((Date.now() / 250) % notes.length);
        const freq = notes[step];
        try {
            const osc = audioCtx.createOscillator();
            const gain = audioCtx.createGain();
            osc.type = 'sawtooth';
            const now = audioCtx.currentTime;
            osc.frequency.setValueAtTime(freq, now);
            gain.gain.setValueAtTime(0.04, now);
            gain.gain.linearRampToValueAtTime(0.005, now + 0.2);
            osc.connect(gain);
            gain.connect(audioCtx.destination);
            osc.start(now);
            osc.stop(now + 0.22);
        } catch (e) {}
    }

    setInterval(playBgmNote, 250);

    // -------------------------------------------------------------
    // 2. TEXTURE & ASSET MANAGER
    // -------------------------------------------------------------
    const textures = {};
    const assetList = [
        ['bg_arena', 'assets/backgrounds/background.png'],
        ['bg_layer1', 'assets/backgrounds/background2.png'],
        ['bg_layer2', 'assets/backgrounds/background3.png'],
        ['bg_layer3', 'assets/backgrounds/background4.png'],
        ['bg_menu', 'assets/backgrounds/main_menu.png'],
        ['samurai_front', 'assets/sprites/samurai_front.png'],
        ['samurai_back', 'assets/sprites/samurai_back.png'],
        ['samurai_attack', 'assets/sprites/samurai_attack.png'],
        ['archer_front', 'assets/sprites/archer_front.png'],
        ['archer_back', 'assets/sprites/archer_back.png'],
        ['archer_attack', 'assets/sprites/archer_attack.png'],
        ['healer_front', 'assets/sprites/healer_front.png'],
        ['healer_back', 'assets/sprites/healer_back.png'],
        ['healer_attack', 'assets/sprites/healer_attack.png'],
        ['psychic_front', 'assets/sprites/psychic_front.png'],
        ['psychic_back', 'assets/sprites/psychic_back.png'],
        ['psychic_attack', 'assets/sprites/psychic_attack.png']
    ];

    let assetsLoaded = 0;
    assetList.forEach(([key, src]) => {
        const img = new Image();
        img.src = src;
        img.onload = () => { assetsLoaded++; };
        img.onerror = () => { assetsLoaded++; };
        textures[key] = img;
    });

    // -------------------------------------------------------------
    // 3. GAME DATA & CLASSES
    // -------------------------------------------------------------
    const CLASS_DATA = {
        SAMURAI: {
            name: 'Samurai',
            type: 'SAMURAI',
            hp: 120, maxHp: 120,
            mana: 30, maxMana: 30,
            attack: 18, defense: 12, speed: 8,
            skills: [
                { id: 1, name: 'Slash', cost: 8, power: 24, desc: 'Quick blade slash.' },
                { id: 2, name: 'Heavy Strike', cost: 15, power: 36, desc: 'Crushing overhead blow.' },
                { id: 3, name: 'Iron Defense', cost: 10, power: 0, buffDef: 6, desc: 'Raise guard defense.' }
            ]
        },
        ARCHER: {
            name: 'Archer',
            type: 'ARCHER',
            hp: 90, maxHp: 90,
            mana: 40, maxMana: 40,
            attack: 22, defense: 8, speed: 12,
            skills: [
                { id: 1, name: 'Quick Shot', cost: 8, power: 22, desc: 'Rapid arrow release.' },
                { id: 2, name: 'Aimed Shot', cost: 14, power: 38, desc: 'Deadly precision snipe.' },
                { id: 3, name: 'Rain of Arrows', cost: 20, power: 45, desc: 'Barrage of arrows.' }
            ]
        },
        HEALER: {
            name: 'Healer',
            type: 'HEALER',
            hp: 100, maxHp: 100,
            mana: 60, maxMana: 60,
            attack: 12, defense: 10, speed: 9,
            skills: [
                { id: 1, name: 'Smite', cost: 10, power: 20, desc: 'Holy energy burst.' },
                { id: 2, name: 'Holy Light', cost: 16, heal: 45, desc: 'Restore 45 HP.' },
                { id: 3, name: 'Divine Shield', cost: 18, buffDef: 8, desc: 'Fortify defense.' }
            ]
        },
        PSYCHIC: {
            name: 'Psychic',
            type: 'PSYCHIC',
            hp: 85, maxHp: 85,
            mana: 70, maxMana: 70,
            attack: 25, defense: 7, speed: 10,
            skills: [
                { id: 1, name: 'Mind Blast', cost: 12, power: 30, desc: 'Mental shockwave.' },
                { id: 2, name: 'Telekinesis', cost: 22, power: 46, desc: 'Hurl kinetic force.' },
                { id: 3, name: 'Psionic Barrier', cost: 15, buffDef: 10, desc: 'Forcefield barrier.' }
            ]
        }
    };

    const GAUNTLET_ENEMIES = [
        { name: 'Rogue Samurai', type: 'SAMURAI', level: 1, hp: 100, maxHp: 100, mana: 25, attack: 14, defense: 10, speed: 7 },
        { name: 'Bandit Archer', type: 'ARCHER', level: 1, hp: 85, maxHp: 85, mana: 30, attack: 17, defense: 7, speed: 11 },
        { name: 'Shadow Psychic', type: 'PSYCHIC', level: 2, hp: 95, maxHp: 95, mana: 50, attack: 22, defense: 8, speed: 9 },
        { name: 'Mini-Boss: Warlord', type: 'SAMURAI', level: 3, hp: 160, maxHp: 160, mana: 40, attack: 22, defense: 14, speed: 8, isMiniBoss: true },
        { name: 'Corrupt Cleric', type: 'HEALER', level: 3, hp: 130, maxHp: 130, mana: 60, attack: 16, defense: 11, speed: 8 },
        { name: 'Elite Marksman', type: 'ARCHER', level: 4, hp: 140, maxHp: 140, mana: 45, attack: 25, defense: 10, speed: 13 },
        { name: 'Mind Flayer', type: 'PSYCHIC', level: 4, hp: 150, maxHp: 150, mana: 80, attack: 28, defense: 9, speed: 10 },
        { name: 'ANCIENT TITAN', type: 'SAMURAI', level: 5, hp: 280, maxHp: 280, mana: 100, attack: 30, defense: 16, speed: 10, isBoss: true }
    ];

    // -------------------------------------------------------------
    // 4. GAME STATE
    // -------------------------------------------------------------
    const STATE = {
        CLASS_SELECT: 'CLASS_SELECT',
        BATTLE: 'BATTLE',
        SKILL_MENU: 'SKILL_MENU',
        ITEM_MENU: 'ITEM_MENU',
        VICTORY: 'VICTORY',
        DEFEAT: 'DEFEAT',
        GAUNTLET_CLEAR: 'GAUNTLET_CLEAR'
    };

    let currentState = STATE.CLASS_SELECT;
    let selectedClassIdx = 0;
    const classKeys = ['SAMURAI', 'ARCHER', 'HEALER', 'PSYCHIC'];

    let player = null;
    let enemy = null;
    let gauntletIndex = 0;
    let isPlayerTurn = true;
    let turnBusy = false;

    // Items
    let potions = 3;
    let ethers = 2;
    let tonics = 1;

    // Typewriter message
    let currentMessage = '';
    let displayedMessage = '';
    let messageCharsVisible = 0;
    let messageTimer = 0;

    // Animations & Particles
    let playerAttacking = false;
    let playerAttackTime = 0;
    let enemyAttacking = false;
    let enemyAttackTime = 0;
    let playerHitFlash = 0;
    let enemyHitFlash = 0;
    let screenShake = 0;

    // Lerp HP/Mana bars
    let playerDisplayHp = 100;
    let enemyDisplayHp = 100;
    let playerDisplayMana = 30;
    let enemyDisplayMana = 30;

    const floatingTexts = [];
    const particles = [];

    // Ambient floating dust motes
    for (let i = 0; i < 28; i++) {
        particles.push({
            x: Math.random() * W,
            y: Math.random() * H,
            vx: (Math.random() - 0.5) * 8,
            vy: -Math.random() * 12 - 4,
            size: Math.random() * 2 + 1,
            alpha: Math.random() * 0.4 + 0.2
        });
    }

    function setMessage(msg) {
        currentMessage = msg;
        displayedMessage = '';
        messageCharsVisible = 0;
        messageTimer = 0;
    }

    function startGauntletFight(idx) {
        gauntletIndex = idx;
        const eData = GAUNTLET_ENEMIES[gauntletIndex];
        enemy = {
            ...eData,
            hp: eData.maxHp,
            mana: eData.maxMana,
            defend: false,
            defBonus: 0
        };
        enemyDisplayHp = enemy.hp;
        enemyDisplayMana = enemy.mana;

        player.defend = false;
        player.defBonus = 0;
        playerDisplayHp = player.hp;
        playerDisplayMana = player.mana;

        isPlayerTurn = (player.speed >= enemy.speed);
        currentState = STATE.BATTLE;
        turnBusy = false;

        const turnOwner = isPlayerTurn ? player.name : enemy.name;
        setMessage(`FIGHT ${gauntletIndex + 1}/8: ${enemy.name} appeared! ${turnOwner} acts first.`);

        if (!isPlayerTurn) {
            setTimeout(executeEnemyTurn, 1400);
        }
    }

    function addDamageText(text, x, y, color = '#ffffff') {
        floatingTexts.push({
            text, x, y,
            vy: -35,
            alpha: 1.0,
            color
        });
    }

    // -------------------------------------------------------------
    // 5. COMBAT ACTIONS
    // -------------------------------------------------------------
    function executePlayerAttack() {
        if (!isPlayerTurn || turnBusy) return;
        turnBusy = true;
        playerAttacking = true;
        playerAttackTime = 0;
        playTone(320, 140, 0.18, 0.3, 'sawtooth');

        setTimeout(() => {
            const isCrit = Math.random() < 0.22;
            const variance = Math.floor(Math.random() * 5) - 2;
            const rawDmg = Math.max(4, player.attack - Math.floor(enemy.defense * 0.4) + variance);
            const dmg = isCrit ? Math.floor(rawDmg * 1.6) : rawDmg;
            const actualDmg = enemy.defend ? Math.max(1, Math.floor(dmg * 0.5)) : dmg;

            enemy.hp = Math.max(0, enemy.hp - actualDmg);
            enemyHitFlash = 0.25;
            screenShake = isCrit ? 10 : 5;
            playTone(isCrit ? 120 : 180, 60, 0.22, 0.35, 'square');

            addDamageText(
                isCrit ? `CRIT -${actualDmg}!` : `-${actualDmg}`,
                640, 240,
                isCrit ? '#ff4d4d' : '#ffffff'
            );

            setMessage(`${player.name} struck ${enemy.name} for ${actualDmg} damage${isCrit ? ' (CRITICAL HIT!)' : ''}.`);

            setTimeout(() => {
                playerAttacking = false;
                checkPostAction();
            }, 600);
        }, 320);
    }

    function executePlayerSkill(skillIdx) {
        if (!isPlayerTurn || turnBusy) return;
        const skill = player.skills[skillIdx];
        if (!skill) return;

        if (player.mana < skill.cost) {
            setMessage(`Not enough MP! (Requires ${skill.cost} MP)`);
            return;
        }

        turnBusy = true;
        player.mana -= skill.cost;
        playTone(420, 680, 0.2, 0.28, 'triangle');

        if (skill.heal) {
            const healed = Math.min(skill.heal, player.maxHp - player.hp);
            player.hp += healed;
            playChime([440, 554, 659, 880], 0.08, 0.25);
            addDamageText(`+${healed}`, 160, 360, '#4ade80');
            setMessage(`${player.name} cast ${skill.name} and restored ${healed} HP!`);
            setTimeout(() => {
                currentState = STATE.BATTLE;
                endPlayerTurn();
            }, 1000);
            return;
        }

        if (skill.buffDef) {
            player.defBonus += skill.buffDef;
            playChime([330, 440, 550], 0.09, 0.25);
            addDamageText(`DEF UP!`, 160, 360, '#38bdf8');
            setMessage(`${player.name} cast ${skill.name}! Defense increased by ${skill.buffDef}.`);
            setTimeout(() => {
                currentState = STATE.BATTLE;
                endPlayerTurn();
            }, 1000);
            return;
        }

        playerAttacking = true;
        playerAttackTime = 0;

        setTimeout(() => {
            const rawDmg = Math.max(6, skill.power + Math.floor(player.attack * 0.4) - Math.floor(enemy.defense * 0.3));
            const actualDmg = enemy.defend ? Math.max(1, Math.floor(rawDmg * 0.5)) : rawDmg;
            enemy.hp = Math.max(0, enemy.hp - actualDmg);
            enemyHitFlash = 0.3;
            screenShake = 8;
            playTone(200, 70, 0.25, 0.35, 'sawtooth');
            addDamageText(`-${actualDmg}`, 640, 240, '#f5cd6e');
            setMessage(`${player.name} unleashed ${skill.name} for ${actualDmg} damage!`);

            setTimeout(() => {
                playerAttacking = false;
                currentState = STATE.BATTLE;
                checkPostAction();
            }, 600);
        }, 320);
    }

    function executePlayerItem(itemIdx) {
        if (!isPlayerTurn || turnBusy) return;
        if (itemIdx === 0) { // Potion
            if (potions <= 0) { setMessage('No Potions remaining!'); return; }
            potions--;
            const heal = Math.min(35, player.maxHp - player.hp);
            player.hp += heal;
            playChime([440, 660, 880], 0.08, 0.25);
            addDamageText(`+${heal}`, 160, 360, '#4ade80');
            setMessage(`${player.name} used a Potion and restored ${heal} HP.`);
        } else if (itemIdx === 1) { // Ether
            if (ethers <= 0) { setMessage('No Ethers remaining!'); return; }
            ethers--;
            const manaHeal = Math.min(25, player.maxMana - player.mana);
            player.mana += manaHeal;
            playChime([520, 680, 840], 0.08, 0.25);
            addDamageText(`+${manaHeal} MP`, 160, 360, '#38bdf8');
            setMessage(`${player.name} used an Ether and restored ${manaHeal} MP.`);
        } else if (itemIdx === 2) { // Tonic
            if (tonics <= 0) { setMessage('No Tonics remaining!'); return; }
            tonics--;
            playChime([440, 580, 720], 0.08, 0.25);
            setMessage(`${player.name} used a Tonic. Status purified!`);
        }
        currentState = STATE.BATTLE;
        turnBusy = true;
        setTimeout(endPlayerTurn, 1000);
    }

    function executePlayerDefend() {
        if (!isPlayerTurn || turnBusy) return;
        turnBusy = true;
        player.defend = true;
        const mpRegen = Math.min(6, player.maxMana - player.mana);
        player.mana += mpRegen;
        playTone(280, 420, 0.15, 0.25, 'triangle');
        addDamageText(`GUARD!`, 160, 360, '#38bdf8');
        setMessage(`${player.name} took a defensive stance! Defense doubled; recovered ${mpRegen} MP.`);
        setTimeout(endPlayerTurn, 1000);
    }

    function endPlayerTurn() {
        player.defend = false;
        if (checkBattleEnd()) return;
        isPlayerTurn = false;
        turnBusy = false;
        setTimeout(executeEnemyTurn, 1000);
    }

    function executeEnemyTurn() {
        if (currentState !== STATE.BATTLE || enemy.hp <= 0) return;
        turnBusy = true;
        enemyAttacking = true;
        enemyAttackTime = 0;
        playTone(260, 120, 0.18, 0.28, 'sawtooth');

        setTimeout(() => {
            const rawDmg = Math.max(3, enemy.attack - Math.floor((player.defense + player.defBonus) * 0.4) + Math.floor(Math.random() * 4) - 2);
            const actualDmg = player.defend ? Math.max(1, Math.floor(rawDmg * 0.5)) : rawDmg;

            player.hp = Math.max(0, player.hp - actualDmg);
            playerHitFlash = 0.25;
            screenShake = 6;
            playTone(160, 80, 0.2, 0.3, 'square');
            addDamageText(`-${actualDmg}`, 160, 360, '#ff4d4d');

            setMessage(`${enemy.name} attacked ${player.name} for ${actualDmg} damage!`);

            setTimeout(() => {
                enemyAttacking = false;
                if (checkBattleEnd()) return;
                isPlayerTurn = true;
                turnBusy = false;
                setMessage(`It is your turn! Select an action (1-6).`);
            }, 700);
        }, 320);
    }

    function checkPostAction() {
        if (checkBattleEnd()) return;
        endPlayerTurn();
    }

    function checkBattleEnd() {
        if (enemy.hp <= 0) {
            enemy.hp = 0;
            turnBusy = true;
            playChime([523, 659, 784, 1046], 0.12, 0.35);
            setMessage(`VICTORY! ${enemy.name} was defeated! Press Space to continue.`);
            setTimeout(() => {
                if (gauntletIndex >= GAUNTLET_ENEMIES.length - 1) {
                    currentState = STATE.GAUNTLET_CLEAR;
                } else {
                    currentState = STATE.VICTORY;
                }
                turnBusy = false;
            }, 800);
            return true;
        }

        if (player.hp <= 0) {
            player.hp = 0;
            turnBusy = true;
            playTone(240, 90, 0.5, 0.35, 'sawtooth');
            setMessage(`${player.name} was defeated... Press Space to return to Menu.`);
            setTimeout(() => {
                currentState = STATE.DEFEAT;
                turnBusy = false;
            }, 800);
            return true;
        }

        return false;
    }

    // -------------------------------------------------------------
    // 6. RENDER ENGINE (6 Visual Pillars)
    // -------------------------------------------------------------
    let lastTime = performance.now();

    function render(now) {
        const dt = Math.min(0.1, (now - lastTime) / 1000);
        lastTime = now;

        update(dt);
        draw();

        requestAnimationFrame(render);
    }

    function update(dt) {
        // Typewriter message progression
        if (messageCharsVisible < currentMessage.length) {
            messageTimer += dt * 36;
            messageCharsVisible = Math.min(currentMessage.length, Math.floor(messageTimer));
            displayedMessage = currentMessage.substring(0, messageCharsVisible);
        }

        // Screen shake decay
        if (screenShake > 0) {
            screenShake = Math.max(0, screenShake - dt * 25);
        }

        // Hit flash decay
        if (playerHitFlash > 0) playerHitFlash = Math.max(0, playerHitFlash - dt * 2.5);
        if (enemyHitFlash > 0) enemyHitFlash = Math.max(0, enemyHitFlash - dt * 2.5);

        // Attack animation timer
        if (playerAttacking) playerAttackTime += dt * 2.5;
        if (enemyAttacking) enemyAttackTime += dt * 2.5;

        // Smooth Lerp Health & Mana
        if (player) {
            playerDisplayHp += (player.hp - playerDisplayHp) * Math.min(1, dt * 8);
            playerDisplayMana += (player.mana - playerDisplayMana) * Math.min(1, dt * 8);
        }
        if (enemy) {
            enemyDisplayHp += (enemy.hp - enemyDisplayHp) * Math.min(1, dt * 8);
            enemyDisplayMana += (enemy.mana - enemyDisplayMana) * Math.min(1, dt * 8);
        }

        // Floating damage texts
        for (let i = floatingTexts.length - 1; i >= 0; i--) {
            const ft = floatingTexts[i];
            ft.y += ft.vy * dt;
            ft.alpha -= dt * 0.9;
            if (ft.alpha <= 0) floatingTexts.splice(i, 1);
        }

        // Ambient particles
        particles.forEach(p => {
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            if (p.y < 0) { p.y = H; p.x = Math.random() * W; }
            if (p.x < 0) p.x = W;
            if (p.x > W) p.x = 0;
        });
    }

    function draw() {
        ctx.save();
        ctx.clearRect(0, 0, W, H);

        // Screen shake offset
        if (screenShake > 0) {
            const ox = (Math.random() - 0.5) * screenShake * 2;
            const oy = (Math.random() - 0.5) * screenShake * 2;
            ctx.translate(ox, oy);
        }

        if (currentState === STATE.CLASS_SELECT) {
            drawClassSelect();
        } else {
            drawBattleScene();
        }

        ctx.restore();
    }

    // -------------------------------------------------------------
    // CLASS SELECT SCREEN
    // -------------------------------------------------------------
    function drawClassSelect() {
        // Background
        if (textures.bg_menu && textures.bg_menu.complete && textures.bg_menu.naturalWidth > 0) {
            ctx.drawImage(textures.bg_menu, 0, 0, W, H);
        } else {
            ctx.fillStyle = '#0f172a';
            ctx.fillRect(0, 0, W, H);
        }

        // Dark slate backdrop tint
        ctx.fillStyle = 'rgba(10, 15, 24, 0.75)';
        ctx.fillRect(0, 0, W, H);

        // Header Title
        ctx.fillStyle = '#f5cd6e';
        ctx.font = '20px PressStart2P, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('SELECT YOUR HERO', W / 2, 70);

        ctx.font = '10px PressStart2P, monospace';
        ctx.fillStyle = '#94a3b8';
        ctx.fillText('Use Left/Right arrows or 1-4, then Press Space/Enter', W / 2, 100);

        // 4 Class Portals
        const cardW = 160;
        const cardH = 260;
        const startX = 40;
        const gap = 28;
        const cardY = 140;

        classKeys.forEach((key, idx) => {
            const cData = CLASS_DATA[key];
            const x = startX + idx * (cardW + gap);
            const isSelected = (idx === selectedClassIdx);

            // Card body
            ctx.fillStyle = isSelected ? '#1c2635' : '#111722';
            ctx.fillRect(x, cardY, cardW, cardH);

            ctx.strokeStyle = isSelected ? '#f5cd6e' : '#334155';
            ctx.lineWidth = isSelected ? 3 : 1;
            ctx.strokeRect(x, cardY, cardW, cardH);

            // Sprite preview
            const sprKey = key.toLowerCase() + '_front';
            const spr = textures[sprKey];
            if (spr && spr.complete && spr.naturalWidth > 0) {
                const sW = 100;
                const sH = (spr.naturalHeight / spr.naturalWidth) * sW;
                ctx.drawImage(spr, x + (cardW - sW) / 2, cardY + 20, sW, Math.min(130, sH));
            }

            // Name
            ctx.fillStyle = isSelected ? '#f5cd6e' : '#e2e8f0';
            ctx.font = '11px PressStart2P, monospace';
            ctx.fillText(cData.name, x + cardW / 2, cardY + 175);

            // Stats
            ctx.fillStyle = '#94a3b8';
            ctx.font = '8px PressStart2P, monospace';
            ctx.fillText(`HP: ${cData.hp}`, x + cardW / 2, cardY + 202);
            ctx.fillText(`MP: ${cData.mana}`, x + cardW / 2, cardY + 218);
            ctx.fillText(`ATK: ${cData.attack}`, x + cardW / 2, cardY + 234);
            ctx.fillText(`SPD: ${cData.speed}`, x + cardW / 2, cardY + 250);

            if (isSelected) {
                // Pointer indicator
                ctx.fillStyle = '#38bdf8';
                ctx.font = '12px PressStart2P, monospace';
                ctx.fillText('▼', x + cardW / 2, cardY - 10);
            }
        });

        // Start button prompt
        ctx.fillStyle = '#4ade80';
        ctx.font = '12px PressStart2P, monospace';
        ctx.fillText('PRESS [SPACE] TO COMMENCE GAUNTLET', W / 2, 460);
    }

    // -------------------------------------------------------------
    // BATTLE SCENE RENDERING
    // -------------------------------------------------------------
    function drawBattleScene() {
        // 1. Layered Backgrounds
        if (textures.bg_arena && textures.bg_arena.complete) {
            ctx.drawImage(textures.bg_arena, 0, 0, W, H);
        } else {
            ctx.fillStyle = '#181b24';
            ctx.fillRect(0, 0, W, H);
        }

        // Ambient particles
        ctx.fillStyle = 'rgba(245, 205, 110, 0.4)';
        particles.forEach(p => {
            ctx.globalAlpha = p.alpha;
            ctx.fillRect(p.x, p.y, p.size, p.size);
        });
        ctx.globalAlpha = 1.0;

        // 2. Battle Pedestals & Shadows (Physical Grounding)
        // Player Pedestal at (160, 420)
        drawPedestal(160, 425, 95, 34, isPlayerTurn, '#00f0ff');
        // Enemy Pedestal at (640, 290)
        drawPedestal(640, 295, 95, 34, !isPlayerTurn, '#ff3344');

        // 3. Characters with dynamic Squash & Stretch
        drawCharacter(player, 160, 420, true, playerAttacking, playerAttackTime, playerHitFlash);
        drawCharacter(enemy, 640, 290, false, enemyAttacking, enemyAttackTime, enemyHitFlash);

        // 4. Overhead Turn Indicator (▼)
        const turnX = isPlayerTurn ? 160 : 640;
        const turnY = (isPlayerTurn ? 245 : 125) + Math.sin(Date.now() / 150) * 4;
        ctx.fillStyle = isPlayerTurn ? '#00f0ff' : '#ff4d4d';
        ctx.font = '14px PressStart2P, monospace';
        ctx.textAlign = 'center';
        ctx.fillText('▼', turnX, turnY);

        // 5. Pro HUD Cards
        // Player Card: Bottom-Left (35, 346)
        drawHudCard(35, 346, player, playerDisplayHp, playerDisplayMana, true);
        // Enemy Card: Top-Right (445, 28)
        drawHudCard(445, 28, enemy, enemyDisplayHp, enemyDisplayMana, false);

        // 6. Floating Damage Numbers
        floatingTexts.forEach(ft => {
            ctx.globalAlpha = Math.max(0, ft.alpha);
            ctx.fillStyle = ft.color;
            ctx.font = '14px PressStart2P, monospace';
            ctx.textAlign = 'center';
            ctx.fillText(ft.text, ft.x, ft.y);
        });
        ctx.globalAlpha = 1.0;

        // 7. Bottom Dialogue & Options Console
        drawBottomConsole();
    }

    // -------------------------------------------------------------
    // 3D STONE BATTLE PEDESTAL
    // -------------------------------------------------------------
    function drawPedestal(cx, cy, rx, ry, isActive, glowColor) {
        // Ambient contact shadow
        ctx.save();
        ctx.beginPath();
        ctx.ellipse(cx, cy + 6, rx + 10, ry + 4, 0, 0, Math.PI * 2);
        ctx.fillStyle = 'rgba(10, 14, 20, 0.6)';
        ctx.fill();

        // Active turn glowing pulse ring
        if (isActive) {
            const pulse = Math.sin(Date.now() / 200) * 0.3 + 0.7;
            ctx.beginPath();
            ctx.ellipse(cx, cy, rx + 8, ry + 4, 0, 0, Math.PI * 2);
            ctx.strokeStyle = glowColor;
            ctx.lineWidth = 3;
            ctx.globalAlpha = pulse;
            ctx.stroke();
            ctx.globalAlpha = 1.0;
        }

        // Stone Dais Lower Rim (Depth)
        ctx.beginPath();
        ctx.ellipse(cx, cy + 8, rx, ry, 0, 0, Math.PI * 2);
        ctx.fillStyle = '#222834';
        ctx.fill();

        // Stone Dais Top Surface
        ctx.beginPath();
        ctx.ellipse(cx, cy, rx, ry, 0, 0, Math.PI * 2);
        ctx.fillStyle = '#3a4454';
        ctx.fill();
        ctx.strokeStyle = '#526075';
        ctx.lineWidth = 2;
        ctx.stroke();
        ctx.restore();
    }

    // -------------------------------------------------------------
    // CHARACTER SPRITE WITH SQUASH & STRETCH
    // -------------------------------------------------------------
    function drawCharacter(char, cx, cy, isPlayer, isAttacking, attackTime, hitFlash) {
        if (!char) return;

        let squashX = 1.0;
        let squashY = 1.0;
        let lungeX = 0;
        let lungeY = 0;

        if (isAttacking) {
            const prog = Math.min(1.0, attackTime);
            if (prog < 0.25) { // Anticipation squash
                squashX = 0.92;
                squashY = 1.08;
            } else if (prog < 0.65) { // Lunge stretch
                const t = Math.sin((prog - 0.25) / 0.4 * Math.PI);
                lungeX = (isPlayer ? 50 : -50) * t;
                lungeY = (isPlayer ? -15 : 15) * t;
                squashX = 1.15;
                squashY = 0.88;
            } else { // Recoil recovery
                squashX = 1.05;
                squashY = 0.95;
            }
        }

        if (hitFlash > 0) {
            squashX = 1.12;
            squashY = 0.88;
        }

        const sprType = char.type.toLowerCase();
        let sprKey = sprType + (isPlayer ? '_back' : '_front');
        if (isAttacking) sprKey = sprType + '_attack';

        const img = textures[sprKey] || textures[sprType + '_front'];

        ctx.save();
        ctx.translate(cx + lungeX, cy + lungeY);
        ctx.scale(squashX, squashY);

        if (img && img.complete && img.naturalWidth > 0) {
            const targetH = 150;
            const targetW = (img.naturalWidth / img.naturalHeight) * targetH;
            ctx.drawImage(img, -targetW / 2, -targetH, targetW, targetH);

            // White hit flash
            if (hitFlash > 0) {
                ctx.globalAlpha = 0.6;
                ctx.fillStyle = '#ffffff';
                ctx.fillRect(-targetW / 2, -targetH, targetW, targetH);
                ctx.globalAlpha = 1.0;
            }
        } else {
            // Stylized placeholder
            ctx.fillStyle = isPlayer ? '#3b82f6' : '#ef4444';
            ctx.fillRect(-35, -120, 70, 120);
        }
        ctx.restore();
    }

    // -------------------------------------------------------------
    // SLATE & BRASS HUD CARD
    // -------------------------------------------------------------
    function drawHudCard(x, y, char, displayHp, displayMana, isPlayer) {
        const cardW = 320;
        const cardH = 82;

        // Card Drop Shadow
        ctx.fillStyle = 'rgba(0, 0, 0, 0.6)';
        ctx.fillRect(x + 4, y + 4, cardW, cardH);

        // Body Panel
        ctx.fillStyle = isPlayer ? '#101822' : '#201618';
        ctx.fillRect(x, y, cardW, cardH);

        // Outer Brass Border
        ctx.strokeStyle = isPlayer ? '#c3a05a' : '#d7874b';
        ctx.lineWidth = 2;
        ctx.strokeRect(x, y, cardW, cardH);

        // Inner Bronze Inset
        ctx.strokeStyle = 'rgba(80, 65, 50, 0.6)';
        ctx.lineWidth = 1;
        ctx.strokeRect(x + 3, y + 3, cardW - 6, cardH - 6);

        // Corner Diamond Rivets
        drawRivet(x + 6, y + 6);
        drawRivet(x + cardW - 6, y + 6);
        drawRivet(x + 6, y + cardH - 6);
        drawRivet(x + cardW - 6, y + cardH - 6);

        // Name & Level
        ctx.fillStyle = '#ffffff';
        ctx.font = '12px PressStart2P, monospace';
        ctx.textAlign = 'left';
        ctx.fillText(`${char.name} Lv.${char.level || 1}`, x + 18, y + 25);

        // Health Bar
        const barX = x + 45;
        const barY = y + 38;
        const barW = 180;
        const barH = 14;

        ctx.fillStyle = '#94a3b8';
        ctx.font = '9px PressStart2P, monospace';
        ctx.fillText('HP', x + 18, y + 49);

        // Bar Track
        ctx.fillStyle = '#0f172a';
        ctx.fillRect(barX, barY, barW, barH);

        // Green Gradient HP Fill
        const hpPct = Math.max(0, Math.min(1, displayHp / char.maxHp));
        const hpGrad = ctx.createLinearGradient(barX, barY, barX + barW * hpPct, barY);
        hpGrad.addColorStop(0, '#22c55e');
        hpGrad.addColorStop(1, '#4ade80');
        ctx.fillStyle = hpGrad;
        ctx.fillRect(barX, barY, barW * hpPct, barH);

        ctx.strokeStyle = '#475569';
        ctx.lineWidth = 1;
        ctx.strokeRect(barX, barY, barW, barH);

        // HP Numbers
        ctx.fillStyle = '#ffffff';
        ctx.font = '8px PressStart2P, monospace';
        ctx.fillText(`${Math.round(displayHp)}/${char.maxHp}`, barX + barW + 10, y + 49);

        // Mana Bar
        const manaY = y + 58;
        ctx.fillStyle = '#94a3b8';
        ctx.fillText('MP', x + 18, y + 69);

        ctx.fillStyle = '#0f172a';
        ctx.fillRect(barX, manaY, barW, barH);

        const mpPct = Math.max(0, Math.min(1, displayMana / char.maxMana));
        const mpGrad = ctx.createLinearGradient(barX, manaY, barX + barW * mpPct, manaY);
        mpGrad.addColorStop(0, '#0284c7');
        mpGrad.addColorStop(1, '#38bdf8');
        ctx.fillStyle = mpGrad;
        ctx.fillRect(barX, manaY, barW * mpPct, barH);

        ctx.strokeStyle = '#475569';
        ctx.strokeRect(barX, manaY, barW, barH);

        // MP Numbers
        ctx.fillStyle = '#ffffff';
        ctx.fillText(`${Math.round(displayMana)}/${char.maxMana}`, barX + barW + 10, y + 69);
    }

    function drawRivet(rx, ry) {
        ctx.save();
        ctx.translate(rx, ry);
        ctx.rotate(Math.PI / 4);
        ctx.fillStyle = '#f5cd6e';
        ctx.fillRect(-2, -2, 4, 4);
        ctx.strokeStyle = '#46321e';
        ctx.lineWidth = 0.8;
        ctx.strokeRect(-2, -2, 4, 4);
        ctx.restore();
    }

    // -------------------------------------------------------------
    // BOTTOM DIALOGUE & OPTIONS CONSOLE
    // -------------------------------------------------------------
    function drawBottomConsole() {
        const boxX = 20;
        const boxY = H - 160;
        const boxW = W - 40;
        const boxH = 148;

        // Box fill & border
        ctx.fillStyle = 'rgba(16, 22, 30, 0.96)';
        ctx.fillRect(boxX, boxY, boxW, boxH);

        ctx.strokeStyle = '#cd9d56';
        ctx.lineWidth = 2;
        ctx.strokeRect(boxX, boxY, boxW, boxH);

        // Inner bronze frame
        ctx.strokeStyle = 'rgba(80, 65, 50, 0.6)';
        ctx.lineWidth = 1;
        ctx.strokeRect(boxX + 3, boxY + 3, boxW - 6, boxH - 6);

        // Dedicated bottom options tray
        const separatorY = boxY + boxH - 36;
        ctx.fillStyle = 'rgba(10, 15, 22, 0.75)';
        ctx.fillRect(boxX + 3, separatorY + 2, boxW - 6, 32);

        // Brass separator line
        ctx.strokeStyle = 'rgba(140, 110, 65, 0.6)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(boxX + 10, separatorY);
        ctx.lineTo(boxX + boxW - 10, separatorY);
        ctx.stroke();

        // 4 Rivets
        drawRivet(boxX + 8, boxY + 8);
        drawRivet(boxX + boxW - 8, boxY + 8);
        drawRivet(boxX + 8, boxY + boxH - 8);
        drawRivet(boxX + boxW - 8, boxY + boxH - 8);

        // Typewriter dialogue message
        ctx.fillStyle = '#ffffff';
        ctx.font = '13px PressStart2P, monospace';
        ctx.textAlign = 'left';

        // Word-wrap message
        const words = displayedMessage.split(' ');
        let line = '';
        let lineY = boxY + 28;
        for (let n = 0; n < words.length; n++) {
            const testLine = line + words[n] + ' ';
            const metrics = ctx.measureText(testLine);
            if (metrics.width > boxW - 50 && n > 0) {
                ctx.fillText(line, boxX + 22, lineY);
                line = words[n] + ' ';
                lineY += 22;
            } else {
                line = testLine;
            }
        }
        ctx.fillText(line, boxX + 22, lineY);

        // Bottom Tray Action Options
        const promptY = separatorY + 22;
        ctx.fillStyle = '#cbd5e1';
        ctx.font = '10px PressStart2P, monospace';

        if (currentState === STATE.SKILL_MENU) {
            let skillText = 'SKILLS: ';
            player.skills.forEach((sk, i) => {
                skillText += `[${i + 1}] ${sk.name} (${sk.cost}MP)  `;
            });
            skillText += '[ESC] Back';
            ctx.fillText(skillText, boxX + 20, promptY);
        } else if (currentState === STATE.ITEM_MENU) {
            ctx.fillText(`[1] Potion (${potions})  [2] Ether (${ethers})  [3] Tonic (${tonics})  [ESC] Back`, boxX + 20, promptY);
        } else if (currentState === STATE.VICTORY || currentState === STATE.GAUNTLET_CLEAR) {
            ctx.fillStyle = '#4ade80';
            ctx.fillText('PRESS [SPACE] TO ADVANCE TO NEXT BATTLE', boxX + 20, promptY);
        } else if (currentState === STATE.DEFEAT) {
            ctx.fillStyle = '#f87171';
            ctx.fillText('PRESS [SPACE] TO RETURN TO CLASS SELECT', boxX + 20, promptY);
        } else {
            ctx.fillText('1: Attack   2: Skill   3: Item   4: Defend   5: Inventory   6: Skill Tree', boxX + 20, promptY);
            ctx.fillStyle = '#94a3b8';
            ctx.font = '9px PressStart2P, monospace';
            ctx.fillText('[F11] Fullscreen', boxX + boxW - 165, promptY);
        }
    }

    // -------------------------------------------------------------
    // 7. INPUT HANDLING (Keyboard & Touch/Mouse)
    // -------------------------------------------------------------
    window.addEventListener('keydown', (e) => {
        initAudio();

        if (currentState === STATE.CLASS_SELECT) {
            if (e.key === 'ArrowLeft') {
                selectedClassIdx = (selectedClassIdx + classKeys.length - 1) % classKeys.length;
                playTone(320, 400, 0.08, 0.15);
            } else if (e.key === 'ArrowRight') {
                selectedClassIdx = (selectedClassIdx + 1) % classKeys.length;
                playTone(320, 400, 0.08, 0.15);
            } else if (e.key >= '1' && e.key <= '4') {
                selectedClassIdx = parseInt(e.key) - 1;
                playTone(320, 400, 0.08, 0.15);
            } else if (e.key === ' ' || e.key === 'Enter') {
                const cKey = classKeys[selectedClassIdx];
                player = {
                    ...CLASS_DATA[cKey],
                    level: 1,
                    defend: false,
                    defBonus: 0
                };
                potions = 3; ethers = 2; tonics = 1;
                playChime([440, 554, 659, 880], 0.1, 0.3);
                startGauntletFight(0);
            }
            return;
        }

        if (currentState === STATE.VICTORY) {
            if (e.key === ' ' || e.key === 'Enter') {
                startGauntletFight(gauntletIndex + 1);
            }
            return;
        }

        if (currentState === STATE.DEFEAT || currentState === STATE.GAUNTLET_CLEAR) {
            if (e.key === ' ' || e.key === 'Enter') {
                currentState = STATE.CLASS_SELECT;
            }
            return;
        }

        if (currentState === STATE.SKILL_MENU) {
            if (e.key === 'Escape') {
                currentState = STATE.BATTLE;
                setMessage('Returned to action menu.');
            } else if (e.key >= '1' && e.key <= '3') {
                executePlayerSkill(parseInt(e.key) - 1);
            }
            return;
        }

        if (currentState === STATE.ITEM_MENU) {
            if (e.key === 'Escape') {
                currentState = STATE.BATTLE;
                setMessage('Returned to action menu.');
            } else if (e.key >= '1' && e.key <= '3') {
                executePlayerItem(parseInt(e.key) - 1);
            }
            return;
        }

        // Standard Combat Menu
        if (currentState === STATE.BATTLE) {
            if (e.key === '1') executePlayerAttack();
            else if (e.key === '2') {
                currentState = STATE.SKILL_MENU;
                setMessage('Select a skill (1-3) or press Esc to return.');
            }
            else if (e.key === '3') {
                currentState = STATE.ITEM_MENU;
                setMessage('Select an item to use (1-3) or press Esc.');
            }
            else if (e.key === '4') executePlayerDefend();
            else if (e.key === '5') setMessage(`INVENTORY: Potions x${potions}, Ethers x${ethers}, Tonics x${tonics}.`);
            else if (e.key === '6') setMessage(`SKILLS: ${player.skills.map(s => s.name).join(', ')}.`);
            else if (e.key === 'f' || e.key === 'F11') toggleFullscreen();
            else if (e.key === 'm' || e.key === 'M') toggleSound();
        }
    });

    // Touch bar button click support
    document.querySelectorAll('.touch-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            initAudio();
            const key = btn.getAttribute('data-key');
            window.dispatchEvent(new KeyboardEvent('keydown', { key }));
        });
    });

    // Canvas click interaction for audio unlock
    canvas.addEventListener('click', () => {
        initAudio();
    });

    // Toolbar buttons
    const btnSound = document.getElementById('btnSound');
    if (btnSound) {
        btnSound.addEventListener('click', toggleSound);
    }

    function toggleSound() {
        initAudio();
        audioEnabled = !audioEnabled;
        if (btnSound) {
            btnSound.textContent = audioEnabled ? '🔊 Audio: ON' : '🔇 Audio: MUTED';
        }
    }

    const btnReset = document.getElementById('btnReset');
    if (btnReset) {
        btnReset.addEventListener('click', () => {
            currentState = STATE.CLASS_SELECT;
            selectedClassIdx = 0;
            setMessage('Returned to Class Selection.');
        });
    }

    const btnFullscreen = document.getElementById('btnFullscreen');
    if (btnFullscreen) {
        btnFullscreen.addEventListener('click', toggleFullscreen);
    }

    function toggleFullscreen() {
        if (!document.fullscreenElement) {
            canvas.requestFullscreen().catch(() => {});
        } else {
            document.exitFullscreen().catch(() => {});
        }
    }

    // Start render loop
    requestAnimationFrame(render);

})();
