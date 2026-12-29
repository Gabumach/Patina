// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Asks for a picture file. `done` gets it as a square "data:image/png" of at most
// `size` pixels. With `cut`, what's too much at the sides goes; without it, the
// rest stays empty. `failed` runs if it's not a picture.
function choosePicture(size, cut, done, failed) {
  var input = document.createElement('input');
  input.type = 'file';
  input.accept = 'image/*,.ico';
  input.className = 'choose-picture';
  input.hidden = true;
  document.querySelectorAll('.choose-picture').forEach(function(old) {
    old.remove();
  });
  document.body.appendChild(input);
  input.onchange = function() {
    var file = input.files[0];
    input.remove();
    if (!file)
      return;
    var reader = new FileReader();
    reader.onload = function() {
      var image = new Image();
      image.onerror = failed;
      image.onload = function() {
        // An SVG can have no size of its own.
        var width = image.naturalWidth || size;
        var height = image.naturalHeight || size;
        var side = cut ? Math.min(width, height) : Math.max(width, height);
        var canvas = document.createElement('canvas');
        canvas.width = canvas.height = Math.min(side, size);
        var scale = canvas.width / side;
        var context = canvas.getContext('2d');
        context.imageSmoothingQuality = 'high';
        context.drawImage(
            image, (side - width) / 2 * scale, (side - height) / 2 * scale,
            width * scale, height * scale);
        done(canvas.toDataURL('image/png'));
      };
      image.src = reader.result;
    };
    reader.onerror = failed;
    reader.readAsDataURL(file);
  };
  input.click();
}
