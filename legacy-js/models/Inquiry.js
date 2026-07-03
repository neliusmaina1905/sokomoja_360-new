// models/Inquiry.js
import mongoose from 'mongoose';

const InquirySchema = new mongoose.Schema({
  buyer:      { type: mongoose.ObjectId, ref: 'User', required: true },
  listing:    { type: mongoose.ObjectId, ref: 'Listing', required: true },
  message:    { type: String, required: true },
  createdAt:  { type: Date,   default: Date.now },
  // any other fields…
});

export default mongoose.models.Inquiry ||
       mongoose.model('Inquiry', InquirySchema);
