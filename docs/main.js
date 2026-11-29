// docs/main.js - Interactive Lightbox & UX helpers
document.addEventListener('DOMContentLoaded', () => {
    const modal = document.getElementById('lightboxModal');
    const modalImg = document.getElementById('modalImage');
    const modalCaption = document.getElementById('modalCaptionText');
    const modalClose = document.getElementById('modalCloseBtn');

    // Attach click listeners to all gallery cards
    document.querySelectorAll('.gallery-card').forEach(card => {
        card.addEventListener('click', () => {
            const img = card.querySelector('img');
            const title = card.querySelector('.gallery-info h3')?.textContent || 'Screenshot';
            const desc = card.querySelector('.gallery-info p')?.textContent || '';

            if (modal && modalImg && img) {
                modalImg.src = img.src;
                modalImg.alt = img.alt;
                if (modalCaption) {
                    modalCaption.innerHTML = `<strong>${title}</strong> &mdash; ${desc}`;
                }
                modal.classList.add('active');
            }
        });
    });

    // Close modal
    function closeModal() {
        if (modal) modal.classList.remove('active');
    }

    if (modalClose) modalClose.addEventListener('click', closeModal);
    if (modal) {
        modal.addEventListener('click', (e) => {
            if (e.target === modal) closeModal();
        });
    }

    window.addEventListener('keydown', (e) => {
        if (e.key === 'Escape') closeModal();
    });
});
